#ifndef TERMINAL_H
#define TERMINAL_H

// Coloca o terminal em modo "cbreak": leitura caractere a caractere, sem
// eco e sem esperar o Enter. A restauração do terminal original é
// registrada automaticamente (atexit) e também tratada em SIGINT.
void terminal_modo_cbreak(void);

// Restaura o terminal ao estado original. Chamada automaticamente ao sair,
// mas pode ser chamada manualmente se necessário.
void terminal_restaurar(void);

// Espera até 'timeout_ms' milissegundos por um caractere em stdin.
// Retorna o caractere lido (0-255), ou -1 se o tempo esgotar sem entrada.
int terminal_ler_caractere(int timeout_ms);

#endif
