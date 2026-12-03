#ifndef PERGUNTAS_H
#define PERGUNTAS_H

#include <stdbool.h>

#define N_PERGUNTAS 50
#define N_ALTERNATIVAS 4

// TAD: a estrutura de PERGUNTA é opaca aqui. Quem inclui este header só
// manipula um ponteiro para PERGUNTA através das funções abaixo — os campos
// internos estão definidos em perguntas.c.
typedef struct pergunta PERGUNTA;

// Lê o banco de perguntas a partir de um arquivo CSV e o carrega em memória.
void carregar_banco_perguntas(const char *caminho_csv);

// Sorteia uma pergunta entre as que foram carregadas.
PERGUNTA *selecionar_pergunta_aleatoria(void);

PERGUNTA *buscar_pergunta_por_id(int id);

bool verificar_resposta(int resposta_usuario, const PERGUNTA *pergunta);

void imprimir_pergunta(const PERGUNTA *pergunta);

int pergunta_get_id(const PERGUNTA *pergunta);

// Pontuação da pergunta, de acordo com sua dificuldade.
int pergunta_valor_pontos(const PERGUNTA *pergunta);

#endif
