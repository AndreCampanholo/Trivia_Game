#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

#include "perguntas.h"

typedef struct player {
  int player_id;
  int score;
  // int multiplier;
  // int num_right_guesses;
  // int num_wrong_guesses;
  // int num_faster_buzzes;
} P;

// Laço na thread de aguardar o sinal do buzzer dos jogadores.
void *await_signal(void *arg) {
  P *player = (P *) arg;

  printf("Jogador %d: thread iniciada, aguardando o buzzer...\n", player->player_id);

  return NULL;
}

int main() {
  srand(time(NULL));
  carregar_banco_perguntas("data/perguntas.csv");

  pthread_t player1_buzzer;
  pthread_t player2_buzzer;
  P player1 = {1, 0};
  P player2 = {2, 0};

  if (pthread_create(&player1_buzzer, NULL, await_signal, &player1) != 0) {
    fprintf(stderr, "Erro ao criar a thread do jogador 1\n");
    return 1;
  }
  if (pthread_create(&player2_buzzer, NULL, await_signal, &player2) != 0) {
    fprintf(stderr, "Erro ao criar a thread do jogador 2\n");
    return 1;
  }

  pthread_join(player1_buzzer, NULL);
  pthread_join(player2_buzzer, NULL);

  printf("Fim da execução.\n");
  return 0;
}