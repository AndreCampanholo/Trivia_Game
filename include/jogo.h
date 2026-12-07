#ifndef JOGO_H
#define JOGO_H

// Executa o jogo completo: carrega o banco de perguntas, cria as threads
// de jogador e de entrada, disputa 'numero_de_rodadas' perguntas e
// imprime o placar final.
void jogo_executar(const char *caminho_csv, int numero_de_rodadas);

#endif
