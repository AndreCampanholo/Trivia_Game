#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "perguntas.h"

#define TAM_ENUNCIADO 256
#define TAM_ALTERNATIVA 128

typedef enum {
  FACIL,
  MEDIO,
  DIFICIL
} DIFICULDADE;

// Definição real do TAD: só perguntas.c conhece estes campos.
struct pergunta {
  int id;
  DIFICULDADE dificuldade;
  char enunciado[TAM_ENUNCIADO];
  char alternativas[N_ALTERNATIVAS][TAM_ALTERNATIVA];
  int resposta_correta; // índice (0 a 3) da alternativa correta
};

static PERGUNTA banco_perguntas[N_PERGUNTAS];
static int total_perguntas_carregadas = 0;

static DIFICULDADE texto_para_dificuldade(const char *texto) {
  if (strcmp(texto, "FACIL") == 0) return FACIL;
  if (strcmp(texto, "MEDIO") == 0) return MEDIO;
  return DIFICIL;
}

static const char *dificuldade_para_texto(DIFICULDADE dificuldade) {
  switch (dificuldade) {
    case FACIL: return "Fácil";
    case MEDIO: return "Médio";
    default: return "Difícil";
  }
}

static void remover_quebra_de_linha(char *linha) {
  size_t len = strlen(linha);
  while (len > 0 && (linha[len - 1] == '\n' || linha[len - 1] == '\r')) {
    linha[--len] = '\0';
  }
}

// Carrega o banco de perguntas a partir de um CSV separado por ';', no formato:
// id;dificuldade;enunciado;alternativa_a;alternativa_b;alternativa_c;alternativa_d;resposta_correta
void carregar_banco_perguntas(const char *caminho_csv) {
  FILE *arquivo = fopen(caminho_csv, "r");
  if (!arquivo) {
    fprintf(stderr, "Erro ao abrir o banco de perguntas: %s\n", caminho_csv);
    exit(1);
  }

  char linha[1024];
  fgets(linha, sizeof(linha), arquivo); // descarta o cabeçalho

  total_perguntas_carregadas = 0;
  while (total_perguntas_carregadas < N_PERGUNTAS && fgets(linha, sizeof(linha), arquivo)) {
    remover_quebra_de_linha(linha);
    if (strlen(linha) == 0) continue;

    PERGUNTA *p = &banco_perguntas[total_perguntas_carregadas];

    p->id = atoi(strtok(linha, ";"));
    p->dificuldade = texto_para_dificuldade(strtok(NULL, ";"));

    strncpy(p->enunciado, strtok(NULL, ";"), TAM_ENUNCIADO - 1);
    p->enunciado[TAM_ENUNCIADO - 1] = '\0';

    for (int i = 0; i < N_ALTERNATIVAS; i++) {
      strncpy(p->alternativas[i], strtok(NULL, ";"), TAM_ALTERNATIVA - 1);
      p->alternativas[i][TAM_ALTERNATIVA - 1] = '\0';
    }

    p->resposta_correta = atoi(strtok(NULL, ";"));

    total_perguntas_carregadas++;
  }

  fclose(arquivo);
}

PERGUNTA *selecionar_pergunta_aleatoria(void) {
  int indice = rand() % total_perguntas_carregadas;
  return &banco_perguntas[indice];
}

PERGUNTA *buscar_pergunta_por_id(int id) {
  for (int i = 0; i < total_perguntas_carregadas; i++) {
    if (banco_perguntas[i].id == id) return &banco_perguntas[i];
  }
  fprintf(stderr, "ID de pergunta inexistente: %d\n", id);
  return NULL;
}

bool verificar_resposta(int resposta_usuario, const PERGUNTA *pergunta) {
  return resposta_usuario == pergunta->resposta_correta;
}

void imprimir_pergunta(const PERGUNTA *pergunta) {
  printf("[%s] %s\n", dificuldade_para_texto(pergunta->dificuldade), pergunta->enunciado);
  for (int i = 0; i < N_ALTERNATIVAS; i++) {
    printf("  %d) %s\n", i, pergunta->alternativas[i]);
  }
}

int pergunta_get_id(const PERGUNTA *pergunta) {
  return pergunta->id;
}

int pergunta_valor_pontos(const PERGUNTA *pergunta) {
  switch (pergunta->dificuldade) {
    case FACIL: return 10;
    case MEDIO: return 20;
    default: return 30;
  }
}
