#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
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
void *await_signal(void *player_id) {
  int *p_id = (int *) player_id;


}

int main() {
  carregar_banco_perguntas("data/perguntas.csv");

  pthread_t player1_buzzer;
  pthread_t player2_buzzer;
  P player1;
  P player2;

  pthread_create(&player1_buzzer, NULL, await_signal, (void *) &player1.player_id);
  pthread_create(&player2_buzzer, NULL, await_signal, (void *) &player2.player_id);

  return 0;
}
