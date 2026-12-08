#include "terminal.h"

/* ------------------------------------------------------------------ *
 * Este arquivo tem duas implementações da mesma interface (terminal.h):
 * uma para Linux/macOS (POSIX, usando termios + select) e outra para
 * Windows (usando conio.h, que já lê tecla a tecla nativamente). O
 * resto do jogo (jogo.c, perguntas.c) não depende de nenhuma das duas
 * diretamente, então ele compila sem alterações nos dois sistemas.
 * ------------------------------------------------------------------ */

#ifdef _WIN32

#include <conio.h>
#include <windows.h>

void terminal_modo_cbreak(void) {
  // No Windows, _kbhit()/_getch() já leem uma tecla por vez, direto do
  // console, sem esperar Enter e sem eco na tela — o equivalente ao
  // modo "cbreak" do Linux já é o comportamento padrão dessas funções.
  // Por isso não há nada para configurar aqui.
}

void terminal_restaurar(void) {
  // Nada foi alterado em terminal_modo_cbreak, então não há nada a
  // restaurar.
}

int terminal_ler_caractere(int timeout_ms) {
  const int passo_ms = 20;
  int decorrido = 0;

  while (decorrido < timeout_ms) {
    if (_kbhit()) {
      int c = _getch();
      // Teclas especiais (setas, F1-F12, Home, etc.) chegam como dois
      // códigos: 0 ou 0xE0 seguido do código real. O jogo só usa teclas
      // comuns ('a', 'l', dígitos, ESC), então descartamos o segundo
      // código para não confundir essas teclas especiais com jogadas.
      if (c == 0 || c == 0xE0) {
        _getch();
        continue;
      }
      return c;
    }
    Sleep(passo_ms);
    decorrido += passo_ms;
  }
  return -1; // tempo esgotado sem nenhuma tecla
}

#else /* POSIX: Linux / macOS */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <sys/select.h>

static struct termios termios_original;
static int modo_cbreak_ativo = 0;

void terminal_restaurar(void) {
  if (modo_cbreak_ativo) {
    tcsetattr(STDIN_FILENO, TCSANOW, &termios_original);
    modo_cbreak_ativo = 0;
  }
}

static void tratador_sinal_saida(int sinal) {
  (void) sinal;
  terminal_restaurar();
  // Reemite o comportamento padrão do sinal depois de restaurar o terminal,
  // para não mascarar o código de saída esperado pelo shell.
  _exit(1);
}

void terminal_modo_cbreak(void) {
  tcgetattr(STDIN_FILENO, &termios_original);

  struct termios cbreak = termios_original;
  // ICANON desligado: não espera Enter, cada tecla chega assim que digitada.
  // ECHO desligado: a tecla do buzzer não aparece na tela.
  // ISIG continua ligado, então Ctrl+C ainda funciona como saída de emergência.
  cbreak.c_lflag &= (unsigned) ~(ICANON | ECHO);
  cbreak.c_cc[VMIN] = 1;
  cbreak.c_cc[VTIME] = 0;

  tcsetattr(STDIN_FILENO, TCSANOW, &cbreak);
  modo_cbreak_ativo = 1;

  atexit(terminal_restaurar);
  signal(SIGINT, tratador_sinal_saida);
}

int terminal_ler_caractere(int timeout_ms) {
  fd_set conjunto_leitura;
  FD_ZERO(&conjunto_leitura);
  FD_SET(STDIN_FILENO, &conjunto_leitura);

  struct timeval tempo_limite;
  tempo_limite.tv_sec = timeout_ms / 1000;
  tempo_limite.tv_usec = (timeout_ms % 1000) * 1000;

  int resultado = select(STDIN_FILENO + 1, &conjunto_leitura, NULL, NULL, &tempo_limite);
  if (resultado <= 0) {
    return -1; // tempo esgotado (ou sinal interrompeu a espera)
  }

  unsigned char caractere;
  ssize_t lidos = read(STDIN_FILENO, &caractere, 1);
  if (lidos != 1) {
    return -1;
  }
  return caractere;
}

#endif
