#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "jogo.h"
#include "perguntas.h"
#include "semaforo.h"
#include "terminal.h"

#define NUM_JOGADORES 2
#define TAM_NOME 32

#define TEMPO_BUZZER_SEG   10
#define TEMPO_RESPOSTA_SEG 8

#define TECLA_SAIR 27 // ESC

/* ------------------------------------------------------------------ *
 * Visão geral da sincronização usada neste arquivo
 *
 * Threads que convivem durante o jogo todo:
 *   - thread principal (main)             -> conduz as rodadas
 *   - thread_entrada                       -> única leitora do teclado
 *   - thread_jogador[0] e thread_jogador[1] -> uma por jogador
 *
 * Toda a leitura do teclado é feita por UMA ÚNICA thread (thread_entrada).
 * Isso evita a condição de corrida de duas threads disputando read() no
 * mesmo stdin (o que faria uma tecla "sumir" para a thread errada). A
 * thread de entrada decide o que cada tecla significa de acordo com a
 * fase atual da rodada (protegida por 'mutex_estado') e sinaliza os
 * jogadores através de semáforos.
 *
 * Semáforos:
 *   sem_turno[i]        -> acorda a thread do jogador i quando é a vez
 *                           dele tentar responder (buzzer vencido ou
 *                           repasse após o outro errar).
 *   sem_resposta_pronta -> acorda o jogador que está respondendo quando
 *                           a thread de entrada captura um dígito válido.
 *   sem_fim_rodada       -> acorda a thread principal quando a rodada
 *                           termina (acerto, os dois erraram, ou tempo
 *                           de buzzer esgotado).
 *
 * mutex_estado protege os campos compartilhados de 'estado' para que a
 * thread de entrada, as threads de jogador e a main nunca leiam/escrevam
 * em cima uma da outra.
 * ------------------------------------------------------------------ */

typedef enum {
  FASE_BUZZER,    // esperando algum jogador apertar o buzzer
  FASE_RESPOSTA,  // um jogador tem a vez de responder
  FASE_FIM        // rodada resolvida, ninguém mais age
} Fase;

typedef struct {
  Fase fase;
  int jogador_da_vez;          // -1 = ninguém; 0 ou 1 durante FASE_RESPOSTA
  int resposta_digitada;       // último dígito (0-3) capturado para o jogador da vez
  int tentativas[NUM_JOGADORES]; // 1 se o jogador já tentou responder nesta pergunta
} EstadoRodada;

typedef struct {
  int indice;
  char nome[TAM_NOME];
  char tecla_buzzer;
  int pontuacao;
} Jogador;

static pthread_mutex_t mutex_estado = PTHREAD_MUTEX_INITIALIZER;
static EstadoRodada estado;

static semaforo_t sem_turno[NUM_JOGADORES];
static semaforo_t sem_resposta_pronta;
static semaforo_t sem_fim_rodada;

static Jogador jogadores[NUM_JOGADORES];
static PERGUNTA *volatile pergunta_atual;
static volatile int jogo_encerrado = 0; // 1 quando o jogador pede para sair (ESC)

static void drenar_semaforo(semaforo_t *sem) {
  while (semaforo_tentar(sem) == 0) {
    // descarta sinais pendentes de uma rodada anterior
  }
}

static void preparar_nova_rodada(PERGUNTA *pergunta) {
  pthread_mutex_lock(&mutex_estado);
  estado.fase = FASE_BUZZER;
  estado.jogador_da_vez = -1;
  estado.resposta_digitada = -1;
  estado.tentativas[0] = 0;
  estado.tentativas[1] = 0;
  pergunta_atual = pergunta;
  pthread_mutex_unlock(&mutex_estado);

  drenar_semaforo(&sem_turno[0]);
  drenar_semaforo(&sem_turno[1]);
  drenar_semaforo(&sem_resposta_pronta);
  drenar_semaforo(&sem_fim_rodada);
}

static void acordar_todos_para_encerrar(void) {
  pthread_mutex_lock(&mutex_estado);
  jogo_encerrado = 1;
  estado.fase = FASE_FIM;
  pthread_mutex_unlock(&mutex_estado);

  semaforo_sinalizar(&sem_turno[0]);
  semaforo_sinalizar(&sem_turno[1]);
  semaforo_sinalizar(&sem_resposta_pronta);
}

/* -------------------------- thread de jogador ------------------------- */

static void *rotina_jogador(void *arg) {
  Jogador *jog = (Jogador *) arg;

  for (;;) {
    // Dorme aqui até que a thread de entrada avise que é a vez deste
    // jogador (porque ele apertou o buzzer primeiro, ou porque o outro
    // jogador acabou de errar e passou a vez).
    semaforo_esperar(&sem_turno[jog->indice]);

    pthread_mutex_lock(&mutex_estado);
    int encerrado = jogo_encerrado;
    pthread_mutex_unlock(&mutex_estado);
    if (encerrado) break;

    printf("\n>>> %s apertou primeiro!\n", jog->nome);
    printf("%s, digite o número da alternativa (%d segundos): ", jog->nome, TEMPO_RESPOSTA_SEG);
    fflush(stdout);

    struct timespec prazo;
    clock_gettime(CLOCK_REALTIME, &prazo);
    prazo.tv_sec += TEMPO_RESPOSTA_SEG;

    int obteve_resposta = (semaforo_esperar_ate(&sem_resposta_pronta, &prazo) == 0);

    pthread_mutex_lock(&mutex_estado);
    if (jogo_encerrado) { pthread_mutex_unlock(&mutex_estado); break; }

    int resposta = estado.resposta_digitada;
    estado.tentativas[jog->indice] = 1;
    int acertou = obteve_resposta && verificar_resposta(resposta, (const PERGUNTA *) pergunta_atual);
    int outro = 1 - jog->indice;
    int outro_ja_tentou = estado.tentativas[outro];
    pthread_mutex_unlock(&mutex_estado);

    if (acertou) {
      int pontos = pergunta_valor_pontos((const PERGUNTA *) pergunta_atual);
      jog->pontuacao += pontos;
      printf("\n%s ACERTOU! +%d pontos (total: %d)\n", jog->nome, pontos, jog->pontuacao);

      pthread_mutex_lock(&mutex_estado);
      estado.fase = FASE_FIM;
      pthread_mutex_unlock(&mutex_estado);
      semaforo_sinalizar(&sem_fim_rodada);
    } else {
      if (!obteve_resposta) {
        printf("\n%s não respondeu a tempo.\n", jog->nome);
      } else {
        printf("\n%s errou!\n", jog->nome);
      }

      if (!outro_ja_tentou) {
        printf("Passando a vez para %s...\n", jogadores[outro].nome);
        pthread_mutex_lock(&mutex_estado);
        estado.jogador_da_vez = outro;
        pthread_mutex_unlock(&mutex_estado);
        semaforo_sinalizar(&sem_turno[outro]); // dá a chance ao outro jogador
      } else {
        printf("Os dois jogadores erraram essa pergunta.\n");
        pthread_mutex_lock(&mutex_estado);
        estado.fase = FASE_FIM;
        pthread_mutex_unlock(&mutex_estado);
        semaforo_sinalizar(&sem_fim_rodada);
      }
    }
  }

  return NULL;
}

/* -------------------------- thread de entrada -------------------------- */

static void *rotina_entrada(void *arg) {
  (void) arg;

  for (;;) {
    pthread_mutex_lock(&mutex_estado);
    int encerrado = jogo_encerrado;
    pthread_mutex_unlock(&mutex_estado);
    if (encerrado) break;

    int c = terminal_ler_caractere(100); // espera até 100ms; depois reavalia a flag de saída
    if (c == -1) continue;

    if (c == TECLA_SAIR) {
      acordar_todos_para_encerrar();
      break;
    }

    pthread_mutex_lock(&mutex_estado);
    Fase fase = estado.fase;
    int jogador_da_vez = estado.jogador_da_vez;
    pthread_mutex_unlock(&mutex_estado);

    if (fase == FASE_BUZZER) {
      int indice_buzinado = -1;
      for (int i = 0; i < NUM_JOGADORES; i++) {
        if (c == jogadores[i].tecla_buzzer) { indice_buzinado = i; break; }
      }
      if (indice_buzinado == -1) continue;

      pthread_mutex_lock(&mutex_estado);
      // Só o primeiro a chegar aqui com fase ainda em FASE_BUZZER vence a
      // disputa; esta seção protegida pelo mutex é a "região crítica" que
      // decide quem ganha o buzzer.
      if (estado.fase == FASE_BUZZER && estado.jogador_da_vez == -1) {
        estado.fase = FASE_RESPOSTA;
        estado.jogador_da_vez = indice_buzinado;
        pthread_mutex_unlock(&mutex_estado);
        semaforo_sinalizar(&sem_turno[indice_buzinado]);
      } else {
        pthread_mutex_unlock(&mutex_estado);
      }
    } else if (fase == FASE_RESPOSTA) {
      if (jogador_da_vez != -1 && c >= '0' && c <= '3') {
        pthread_mutex_lock(&mutex_estado);
        estado.resposta_digitada = c - '0';
        pthread_mutex_unlock(&mutex_estado);
        semaforo_sinalizar(&sem_resposta_pronta);
      }
    }
    // em FASE_FIM, teclas são ignoradas até a próxima rodada começar
  }

  return NULL;
}

/* ------------------------------- main loop ------------------------------ */

static void pedir_nome(const char *pergunta_prompt, char *destino) {
  printf("%s", pergunta_prompt);
  fflush(stdout);
  if (fgets(destino, TAM_NOME, stdin) != NULL) {
    size_t len = strlen(destino);
    while (len > 0 && (destino[len - 1] == '\n' || destino[len - 1] == '\r')) {
      destino[--len] = '\0';
    }
  }
  if (strlen(destino) == 0) {
    strncpy(destino, "Jogador", TAM_NOME - 1);
  }
}

void jogo_executar(const char *caminho_csv, int numero_de_rodadas) {
  carregar_banco_perguntas(caminho_csv);

  jogadores[0].indice = 0;
  jogadores[0].tecla_buzzer = 'a';
  jogadores[0].pontuacao = 0;
  jogadores[1].indice = 1;
  jogadores[1].tecla_buzzer = 'l';
  jogadores[1].pontuacao = 0;

  printf("=== TRIVIA - Disputa de Buzzer ===\n\n");
  pedir_nome("Nome do jogador 1 (buzzer = tecla 'a'): ", jogadores[0].nome);
  pedir_nome("Nome do jogador 2 (buzzer = tecla 'l'): ", jogadores[1].nome);

  printf("\nRegras:\n");
  printf("- A pergunta aparece na tela. O primeiro a apertar sua tecla de buzzer\n");
  printf("  (%s='a', %s='l') ganha o direito de responder.\n", jogadores[0].nome, jogadores[1].nome);
  printf("- Quem ganhar o buzzer tem %d segundos para digitar o número da alternativa.\n", TEMPO_RESPOSTA_SEG);
  printf("- Se errar ou não responder a tempo, a vez passa para o outro jogador.\n");
  printf("- Pressione ESC a qualquer momento para encerrar o jogo.\n");
  printf("\nPressione qualquer tecla para começar...\n");
  getchar();

  terminal_modo_cbreak();

  pthread_t thread_entrada;
  pthread_t thread_jogador[NUM_JOGADORES];

  semaforo_iniciar(&sem_turno[0], 0);
  semaforo_iniciar(&sem_turno[1], 0);
  semaforo_iniciar(&sem_resposta_pronta, 0);
  semaforo_iniciar(&sem_fim_rodada, 0);

  pthread_create(&thread_entrada, NULL, rotina_entrada, NULL);
  for (int i = 0; i < NUM_JOGADORES; i++) {
    pthread_create(&thread_jogador[i], NULL, rotina_jogador, &jogadores[i]);
  }

  int perguntas_usadas[N_PERGUNTAS];
  memset(perguntas_usadas, 0, sizeof(perguntas_usadas));
  int total_usadas = 0;

  for (int rodada = 1; rodada <= numero_de_rodadas && total_usadas < N_PERGUNTAS; rodada++) {
    pthread_mutex_lock(&mutex_estado);
    int encerrado = jogo_encerrado;
    pthread_mutex_unlock(&mutex_estado);
    if (encerrado) break;

    PERGUNTA *pergunta;
    do {
      pergunta = selecionar_pergunta_aleatoria();
    } while (perguntas_usadas[pergunta_get_id(pergunta)]);
    perguntas_usadas[pergunta_get_id(pergunta)] = 1;
    total_usadas++;

    preparar_nova_rodada(pergunta);

    printf("\n==================== Pergunta %d/%d ====================\n", rodada, numero_de_rodadas);
    imprimir_pergunta(pergunta);

    printf("\n>>> Apertem o buzzer! Vocês tem %d segundos ('a' = %s, 'l' = %s).\n",
           TEMPO_BUZZER_SEG, jogadores[0].nome, jogadores[1].nome);

    struct timespec inicio, agora;
    clock_gettime(CLOCK_MONOTONIC, &inicio);
    int venceu_buzzer = 0;

    while (1) {
      clock_gettime(CLOCK_MONOTONIC, &agora);
      double decorrido = (agora.tv_sec - inicio.tv_sec) + (agora.tv_nsec - inicio.tv_nsec) / 1e9;
      if (decorrido >= TEMPO_BUZZER_SEG) break;

      pthread_mutex_lock(&mutex_estado);
      Fase fase = estado.fase;
      int encerrou = jogo_encerrado;
      pthread_mutex_unlock(&mutex_estado);
      if (encerrou) break;
      if (fase != FASE_BUZZER) { venceu_buzzer = 1; break; }

      struct timespec pequena_espera = {0, 100 * 1000 * 1000}; // 100ms
      nanosleep(&pequena_espera, NULL);
    }

    pthread_mutex_lock(&mutex_estado);
    int encerrado_apos_buzzer = jogo_encerrado;
    pthread_mutex_unlock(&mutex_estado);
    if (encerrado_apos_buzzer) break;

    if (!venceu_buzzer) {
      pthread_mutex_lock(&mutex_estado);
      estado.fase = FASE_FIM;
      pthread_mutex_unlock(&mutex_estado);
      printf("\nTempo esgotado! Ninguém apertou o buzzer.\n");
    } else {
      // Espera a(s) thread(s) de jogador resolverem a rodada (acerto,
      // os dois erraram, ou o jogo foi encerrado pelo ESC).
      semaforo_esperar(&sem_fim_rodada);
    }

    printf("\n--- Placar ---\n");
    for (int i = 0; i < NUM_JOGADORES; i++) {
      printf("%s: %d pontos\n", jogadores[i].nome, jogadores[i].pontuacao);
    }
  }

  acordar_todos_para_encerrar();

  pthread_join(thread_entrada, NULL);
  for (int i = 0; i < NUM_JOGADORES; i++) {
    pthread_join(thread_jogador[i], NULL);
  }

  semaforo_destruir(&sem_turno[0]);
  semaforo_destruir(&sem_turno[1]);
  semaforo_destruir(&sem_resposta_pronta);
  semaforo_destruir(&sem_fim_rodada);

  terminal_restaurar();

  printf("\n=== FIM DE JOGO ===\n");
  printf("Placar final:\n");
  for (int i = 0; i < NUM_JOGADORES; i++) {
    printf("  %s: %d pontos\n", jogadores[i].nome, jogadores[i].pontuacao);
  }

  if (jogadores[0].pontuacao > jogadores[1].pontuacao) {
    printf("\n%s venceu!\n", jogadores[0].nome);
  } else if (jogadores[1].pontuacao > jogadores[0].pontuacao) {
    printf("\n%s venceu!\n", jogadores[1].nome);
  } else {
    printf("\nEmpate!\n");
  }
}
