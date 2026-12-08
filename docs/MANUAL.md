# Trivia Game — Disputa de Buzzer

Trabalho da disciplina SSC0140 — Sistemas Operacionais I (ICMC-USP).
Jogo de perguntas e respostas com dois jogadores no mesmo teclado, em
que a sincronização entre jogadores é feita com **threads** e
**semáforos** (POSIX pthreads).

## 1. Requisitos

O jogo roda tanto em **Linux/macOS** quanto em **Windows**. A lógica de
threads e semáforos (`src/jogo.c`, `src/perguntas.c`) é a mesma nos dois
sistemas; só a leitura do teclado (`src/terminal.c`) tem uma
implementação específica para cada um, escolhida automaticamente em
tempo de compilação (`#ifdef _WIN32`).

- **Linux/macOS**: `gcc` com suporte a C99+ e à libpthread do sistema
  (`pthread.h`, `semaphore.h`, já vêm com o sistema).
- **Windows**: é necessário o **MinGW-w64** com o modelo de threads
  **POSIX** (não o modelo "win32"), pois é essa variante que implementa
  de verdade `pthread.h` e `semaphore.h` — não dá para compilar este
  projeto com o MSVC puro (Visual Studio "cl.exe"), que não tem essas
  bibliotecas. A forma mais simples de conseguir isso é pelo **MSYS2**:

  1. Instale o [MSYS2](https://www.msys2.org/).
  2. Abra o terminal **"MSYS2 MinGW64"** (não o "MSYS2 MSYS" nem o
     "UCRT64" — o importante é usar o ambiente `mingw64`, que traz o
     GCC com threads POSIX).
  3. Instale as ferramentas de compilação:
     ```bash
     pacman -S --needed mingw-w64-x86_64-gcc make
     ```
  4. Navegue até a pasta do projeto e compile normalmente com `make`
     (veja a seção abaixo) — o Makefile detecta o Windows sozinho e
     gera `trivia.exe`.

## 2. Compilação

```bash
make
```

No Windows, rode esse mesmo comando dentro do terminal "MSYS2 MinGW64".
O Makefile detecta o sistema operacional automaticamente e gera
`trivia.exe` (em vez de `trivia`), a partir dos mesmos fontes em
`src/`. Para apagar o binário gerado, use `make clean`.

## 3. Como jogar

Linux/macOS:
```bash
./trivia
```

Windows (dentro do terminal MSYS2 MinGW64):
```bash
./trivia.exe
```

1. O jogo pede o nome dos dois jogadores (jogador 1 e jogador 2).
2. As regras são exibidas e o terminal entra em modo "cbreak" (as teclas
   são capturadas assim que digitadas, sem precisar apertar Enter, e sem
   aparecer na tela).
3. A cada rodada, uma pergunta sorteada do banco (`data/perguntas.csv`)
   é exibida com suas 4 alternativas.
4. **Buzzer**: o jogador 1 aperta `a`, o jogador 2 aperta `l`. Quem
   apertar primeiro ganha o direito de responder.
5. Quem ganhou o buzzer tem 8 segundos para digitar o número da
   alternativa correta (`0` a `3`).
   - Se acertar, ganha os pontos da pergunta (10/20/30, conforme a
     dificuldade) e a rodada acaba.
   - Se errar ou não responder a tempo, a vez passa para o outro
     jogador, que tem sua própria chance de responder.
   - Se os dois errarem, a rodada acaba sem ninguém pontuar.
6. Se ninguém apertar o buzzer em 10 segundos, a rodada é perdida e o
   jogo passa para a próxima pergunta.
7. O jogo dura 10 perguntas (ou até você apertar **ESC**, que encerra a
   qualquer momento e mostra o placar final).

Ao final, o placar de cada jogador e o vencedor são exibidos, e o
terminal volta ao modo normal automaticamente.

## 4. Organização do código fonte

- `src/perguntas.c` / `include/perguntas.h` — TAD do banco de
  perguntas (carrega o CSV, sorteia perguntas, confere respostas).
- `src/terminal.c` / `include/terminal.h` — coloca o terminal em modo
  "cbreak" (leitura de uma tecla por vez, sem eco, sem esperar Enter) e
  oferece uma leitura de caractere com timeout. Este arquivo tem duas
  implementações da mesma interface, escolhidas com `#ifdef _WIN32`:
  uma usando `termios`/`select` (Linux/macOS) e outra usando `conio.h`
  (Windows). Junto com `semaforo.c`, é um dos dois arquivos do projeto
  que dependem do sistema operacional — `jogo.c` e `perguntas.c` são
  iguais em todos.
- `src/semaforo.c` / `include/semaforo.h` — camada portável de
  semáforos (`semaforo_t`). No Linux e no Windows cada função apenas
  repassa para a chamada POSIX correspondente (`semaforo_esperar` →
  `sem_wait`, `semaforo_esperar_ate` → `sem_timedwait`, etc.). No macOS,
  que não implementa semáforos POSIX sem nome (`sem_init` falha com
  `ENOSYS`) nem `sem_timedwait`, o semáforo é feito com contador +
  `pthread_mutex_t` + `pthread_cond_t`, com a mesma semântica.
- `src/jogo.c` / `include/jogo.h` — **todo o uso de threads e
  semáforos está aqui**, descrito em detalhes abaixo.
- `src/main.c` — ponto de entrada, apenas chama `jogo_executar`.

## 5. Explicação das threads

O jogo mantém, ao mesmo tempo, **4 threads**:

| Thread | Função | Arquivo:linha |
|---|---|---|
| `main` | conduz as rodadas, mostra a pergunta, controla o tempo do buzzer | `src/jogo.c`, `jogo_executar` |
| `thread_entrada` | única thread que lê o teclado | `src/jogo.c`, `rotina_entrada` |
| `thread_jogador[0]` | lógica do jogador 1 ao responder | `src/jogo.c`, `rotina_jogador` |
| `thread_jogador[1]` | lógica do jogador 2 ao responder | `src/jogo.c`, `rotina_jogador` |

As duas threads de jogador e a thread de entrada são criadas **uma
única vez**, no início do jogo (`pthread_create`, em `jogo_executar`),
e ficam vivas durante todas as rodadas — elas dormem em um semáforo
entre uma rodada e outra, em vez de serem recriadas a cada pergunta.

**Por que uma thread por jogador?** Isso modela diretamente a ideia do
jogo: cada jogador tem um fluxo de execução independente que só "acorda"
quando é a sua vez de agir (ganhou o buzzer, ou o adversário acabou de
errar e passou a vez). Enquanto um jogador está respondendo, a thread do
outro jogador está bloqueada em `sem_wait`, sem gastar CPU.

**Por que uma única thread de entrada, e não uma leitura de teclado em
cada thread de jogador?** Se duas threads chamassem `read()` no mesmo
`stdin` ao mesmo tempo, o kernel entregaria cada tecla digitada para
*apenas uma* das chamadas pendentes, de forma não determinística — ou
seja, a tecla do jogador 1 poderia ser "roubada" pela thread do jogador
2 (que a descartaria por não reconhecê-la), fazendo o jogador 1 nunca
ver sua própria tecla. Concentrar toda a leitura em uma única thread
elimina essa corrida: só existe um leitor de `stdin`, e ele decide, de
forma determinística e protegida por mutex, o que cada tecla significa
antes de sinalizar a thread certa.

## 6. Explicação dos semáforos

Quatro semáforos (`sem_t`, POSIX) coordenam as 4 threads. No código
eles são declarados como `semaforo_t` e usados pelas funções de
`semaforo.h`, que no Linux são exatamente as chamadas `sem_*` citadas na
tabela abaixo (veja a seção 4 para o caso do macOS):

| Semáforo | Inicializado em | Postado (`sem_post`) por | Esperado (`sem_wait`/`sem_timedwait`) por | Para quê |
|---|---|---|---|---|
| `sem_turno[0]` / `sem_turno[1]` | `jogo_executar` (`sem_init`, valor 0) | `rotina_entrada` (buzzer vencido) e `rotina_jogador` (repasse de turno) | `rotina_jogador` | Acordar a thread do jogador certo quando é a vez dele responder |
| `sem_resposta_pronta` | `jogo_executar` | `rotina_entrada` (dígito de resposta capturado) | `rotina_jogador` (com `sem_timedwait`, usando prazo de 8s) | Entregar a resposta digitada ao jogador que está respondendo, respeitando o tempo limite |
| `sem_fim_rodada` | `jogo_executar` | `rotina_jogador` (acerto ou os dois erraram) | `jogo_executar` (thread principal) | Avisar a thread principal que pode avançar para a próxima pergunta |

Além dos semáforos, um `pthread_mutex_t mutex_estado` protege a struct
compartilhada `EstadoRodada` (fase da rodada, de quem é a vez, último
dígito digitado, quem já tentou responder). Essa é a **região crítica**
da disputa do buzzer: quando duas teclas de buzzer chegam quase ao
mesmo tempo, é o `pthread_mutex_lock`/`unlock` em torno da checagem
`estado.fase == FASE_BUZZER && estado.jogador_da_vez == -1` (em
`rotina_entrada`) que garante que **apenas um** jogador vença a
disputa, mesmo que as teclas sejam processadas em sequência muito
rápida.

**Por que semáforos em vez de só o mutex?** O mutex resolve a exclusão
mútua sobre os dados compartilhados (quem venceu o buzzer, qual foi a
resposta), mas não resolve "acordar uma thread quando um evento
acontece" — para isso são usados os semáforos, como variáveis de
condição: `sem_turno[i]` financia o "sinal verde" para o jogador `i`
agir, e `sem_fim_rodada` financia o aviso "pode seguir para a próxima
pergunta" para a thread principal. O uso de `sem_timedwait` em
`rotina_jogador` ainda implementa o cronômetro de resposta (8 segundos)
sem precisar de uma thread de relógio dedicada: se o semáforo não for
sinalizado a tempo, a espera simplesmente retorna com timeout e o
jogador é tratado como se tivesse errado.

Ao final do jogo (fim das rodadas ou tecla `ESC`), a função
`acordar_todos_para_encerrar` posta todos os semáforos de turno e de
resposta para garantir que nenhuma thread fique presa em `sem_wait`
esperando um evento que nunca vai ocorrer; cada thread, ao acordar,
verifica a flag `jogo_encerrado` e retorna, permitindo que
`pthread_join` finalize todas elas antes do programa encerrar.
