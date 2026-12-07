#include <stdlib.h>
#include <time.h>

#include "jogo.h"

#define NUMERO_DE_RODADAS 10

int main(void) {
  srand((unsigned) time(NULL));
  jogo_executar("data/perguntas.csv", NUMERO_DE_RODADAS);
  return 0;
}
