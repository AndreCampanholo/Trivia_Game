# Roteiro do vídeo de apresentação — Trivia Game (Disputa de Buzzer)

Disciplina: SSC0140 — Sistemas Operacionais I (ICMC-USP)
Duração estimada total: **7 a 9 minutos**
Grupo: 3 integrantes — chamados aqui de **Integrante A**, **Integrante B**
e **Integrante C** (troque pelos nomes reais e distribua as falas como
preferir; o importante, pela especificação, é que **todos apareçam e
falem** em algum trecho).

Checklist do que a especificação exige, e onde isso entra no roteiro:
- [x] Todos os integrantes presentes e com fala gravada → cada um tem um bloco.
- [x] O jogo é apresentado sendo jogado → Bloco 2.
- [x] Explicação no código fonte dos pontos de Threads → Bloco 3.
- [x] Explicação no código fonte dos pontos de Semáforo → Bloco 4.

Gravem com a tela do terminal/editor em compartilhamento de tela e os
rostos visíveis (webcam em um canto, se o professor exigir identificação
visual; se não for obrigatório, apenas a voz registrada já atende ao
"falas registradas").

---

## Bloco 1 — Abertura (Integrante A) · ~45s

**[Tela: slide ou terminal com `cat README.md`, ou só vocês de câmera]**

> "Oi, boa tarde! Somos o grupo [NOMES], e esse é o nosso trabalho de
> Sistemas Operacionais: um jogo de trivia — perguntas e respostas —
> jogado por duas pessoas no mesmo teclado, em que a disputa de quem
> responde primeiro é resolvida com **threads** e **semáforos** do
> POSIX, em C.
>
> A ideia é simples: aparece uma pergunta na tela, e os dois jogadores
> competem para apertar sua tecla de 'buzzer' primeiro. Quem aperta
> primeiro ganha o direito de responder; se errar, a vez passa para o
> outro. Toda essa disputa — quem chegou primeiro, quem está
> respondendo, o cronômetro — é coordenada por quatro semáforos e um
> mutex, rodando em quatro threads ao mesmo tempo.
>
> Vamos mostrar o jogo funcionando e depois entrar no código para
> explicar onde e por que usamos cada thread e cada semáforo."

---

## Bloco 2 — Demonstração jogando (Integrante B) · ~2 a 3 min

**[Tela: terminal, `make` seguido de `./trivia`]**

> "Agora vamos jogar de verdade para vocês verem funcionando."

Passos a executar e narrar **enquanto joga** (peça para um terceiro
colega — Integrante C — ser o segundo jogador, já que o jogo é para
duas pessoas):

1. Rodar `make` e depois `./trivia` — comentar que o Makefile compila
   tudo com `-pthread`.
2. Digitar os nomes dos dois jogadores quando pedido.
3. Ler as regras na tela e comentar em voz alta:
   > "Jogador 1 aperta a tecla 'a', jogador 2 aperta 'l'. Quem apertar
   > primeiro tem 8 segundos para responder; se errar, passa a vez."
4. Apertar qualquer tecla para começar.
5. Jogar **pelo menos 3 rodadas**, mostrando os três cenários possíveis
   para comprovar a funcionalidade:
   - **Acerto de primeira**: um jogador buza e acerta — mostrar a
     pontuação subindo no placar.
   - **Erro e repasse de vez**: um jogador buza, erra de propósito, e
     mostrar o outro jogador ganhando a chance de responder.
   - **Timeout**: não apertar o buzzer e deixar o tempo esgotar, para
     mostrar a mensagem de "tempo esgotado".
6. Apertar **ESC** para encerrar o jogo antes do fim das 10 perguntas,
   mostrando que o placar final aparece e o programa encerra de forma
   limpa (sem travar o terminal).

> "Viram que o jogo reage na hora à tecla de buzzer, respeita o tempo
> de resposta, e consegue até ser encerrado a qualquer momento sem
> travar nada — isso é tudo coordenado por threads e semáforos, que a
> gente vai mostrar agora no código."

---

## Bloco 3 — Threads no código (Integrante C) · ~2 min

**[Tela: abrir `src/jogo.c` no editor]**

> "No nosso jogo existem quatro threads rodando o tempo todo: a thread
> principal, uma thread que só lê o teclado, e uma thread para cada
> jogador."

Mostrar e comentar, em ordem, os seguintes trechos (abrir o arquivo e
rolar até as linhas indicadas):

1. **Criação das threads**, em `jogo_executar` (por volta da linha
   `293-296`):
   ```c
   pthread_create(&thread_entrada, NULL, rotina_entrada, NULL);
   for (int i = 0; i < NUM_JOGADORES; i++) {
     pthread_create(&thread_jogador[i], NULL, rotina_jogador, &jogadores[i]);
   }
   ```
   > "Aqui criamos as três threads auxiliares logo no começo do jogo:
   > uma de entrada e uma para cada um dos dois jogadores. Elas ficam
   > vivas durante o jogo inteiro, não são recriadas a cada pergunta."

2. **Thread de cada jogador**, função `rotina_jogador` (linha `118`):
   > "Cada jogador tem sua própria thread, que fica dormindo esperando
   > a vez dele. Quando ele ganha o buzzer ou o adversário erra e passa
   > a vez, essa thread acorda, mostra a contagem de tempo para
   > responder, confere a resposta e decide se pontua, repassa a vez,
   > ou encerra a rodada."

3. **Thread de entrada** (`rotina_entrada`, linha `189`):
   > "Explicação importante: só existe **uma** thread lendo o teclado
   > no jogo inteiro, mesmo tendo dois jogadores. Se cada thread de
   > jogador lesse o teclado por conta própria, o sistema operacional
   > poderia entregar a tecla de um jogador para a chamada de leitura
   > da thread do *outro* jogador — e essa tecla se perderia, porque
   > quem a recebeu não ia reconhecê-la. É uma corrida clássica de
   > múltiplas threads competindo pelo mesmo recurso. Por isso
   > centralizamos a leitura numa única thread, que decide o que cada
   > tecla significa e manda sinal para a thread certa."

4. **Encerramento das threads** (`pthread_join`, final de
   `jogo_executar`, por volta da linha `367-369`):
   > "Quando o jogo acaba — seja pelas 10 perguntas ou pelo ESC — a
   > função `acordar_todos_para_encerrar` avisa todas as threads, e
   > damos `pthread_join` nelas para garantir que todas terminem
   > corretamente antes do programa sair."

---

## Bloco 4 — Semáforos no código (Integrante A ou B) · ~2 min

**[Tela: continuar em `src/jogo.c`, mesmo arquivo]**

> "Agora a parte dos semáforos, que é o coração da sincronização entre
> as threads."

1. **Declaração e inicialização** (por volta das linhas `75-77` e
   `288-291`):
   ```c
   static sem_t sem_turno[NUM_JOGADORES];
   static sem_t sem_resposta_pronta;
   static sem_t sem_fim_rodada;
   ...
   sem_init(&sem_turno[0], 0, 0);
   sem_init(&sem_turno[1], 0, 0);
   sem_init(&sem_resposta_pronta, 0, 0);
   sem_init(&sem_fim_rodada, 0, 0);
   ```
   > "Temos quatro semáforos POSIX, todos iniciados em zero — ou seja,
   > no começo nenhuma thread tem permissão para avançar; elas ficam
   > bloqueadas até alguém sinalizar."

2. **`sem_turno[i]` — quem pode responder** (`rotina_entrada`, linha
   `222-226`):
   ```c
   if (estado.fase == FASE_BUZZER && estado.jogador_da_vez == -1) {
     estado.fase = FASE_RESPOSTA;
     estado.jogador_da_vez = indice_buzinado;
     pthread_mutex_unlock(&mutex_estado);
     sem_post(&sem_turno[indice_buzinado]);
   }
   ```
   > "Quando a thread de entrada detecta a tecla de buzzer, ela checa,
   > *dentro de uma seção protegida por mutex*, se ainda não tinha
   > ninguém com a vez. Só o primeiro a passar por essa checagem
   > consegue marcar a vez para si e dar `sem_post` no semáforo do seu
   > jogador. Essa combinação de mutex + semáforo é o que garante que,
   > mesmo que os dois jogadores apertem o buzzer quase ao mesmo
   > tempo, só um deles vença a disputa — testamos isso inclusive com
   > o ThreadSanitizer, para confirmar que não existe condição de
   > corrida aqui."

   E do lado de quem espera, em `rotina_jogador` (linha `125`):
   ```c
   sem_wait(&sem_turno[jog->indice]);
   ```
   > "A thread do jogador fica bloqueada exatamente aqui até receber
   > esse sinal — sem gastar CPU enquanto espera."

3. **`sem_resposta_pronta` — a resposta chegando com prazo** (linha
   `139-140` e `234-235`):
   ```c
   clock_gettime(CLOCK_REALTIME, &prazo);
   prazo.tv_sec += TEMPO_RESPOSTA_SEG;
   int obteve_resposta = (sem_timedwait(&sem_resposta_pronta, &prazo) == 0);
   ```
   > "Aqui usamos `sem_timedwait`, uma variação do `sem_wait` que
   > aceita um prazo. É assim que implementamos o cronômetro de 8
   > segundos para responder, sem precisar de uma thread de relógio à
   > parte: se o semáforo não for sinalizado a tempo, a função retorna
   > sozinha avisando que o tempo estourou, e tratamos isso como uma
   > resposta errada."

4. **`sem_fim_rodada` — avisando a thread principal** (linha `160` e
   `179`, e o `sem_wait` correspondente por volta da linha `356`):
   ```c
   sem_post(&sem_fim_rodada); // em rotina_jogador, quando a rodada termina
   ...
   sem_wait(&sem_fim_rodada); // em jogo_executar, a thread principal esperando
   ```
   > "Enquanto os jogadores disputam a rodada, a thread principal fica
   > bloqueada nesse semáforo. Assim que alguém acerta, ou os dois
   > erram, uma das threads de jogador sinaliza, e a principal acorda
   > para seguir para a próxima pergunta."

5. **Fechamento rápido sobre o mutex**:
   > "Vale destacar que o mutex (`mutex_estado`) e os semáforos
   > resolvem problemas diferentes: o mutex garante exclusão mútua ao
   > ler e escrever os dados compartilhados da rodada; os semáforos
   > são usados como sinalização entre threads — "pode agir agora" ou
   > "esse evento já aconteceu" — exatamente como variáveis de
   > condição."

---

## Bloco 5 — Encerramento (todos, ou quem ficou de fora até aqui) · ~30s

**[Tela: de volta para os três, câmera ou terminal]**

> "Resumindo: o jogo usa quatro threads — a principal, a de entrada de
> teclado e uma para cada jogador — coordenadas por um mutex e quatro
> semáforos, que resolvem tanto a exclusão mútua da disputa de buzzer
> quanto a sinalização de turno, resposta e timeout. Valeu pela
> atenção!"

(Se algum integrante ainda não falou nada até aqui, aproveite este
bloco para garantir que todos tenham fala registrada, por exemplo
dividindo a frase de encerramento entre os três.)

---

## Dicas práticas de gravação

- Testem o `make` e o `./trivia` **antes** de gravar, para não perder
  tempo com erro de compilação ao vivo.
- Gravem o Bloco 2 (jogatina) em uma janela de terminal grande o
  suficiente para o texto ficar legível no vídeo.
- Se o OBS/gravador cortar o áudio do teclado: tudo bem, o jogo não
  depende de som, só precisa aparecer a tela reagindo.
- Podem gravar os blocos em tomadas separadas e editar depois — a
  especificação só pede que o vídeo final tenha todos com fala
  registrada e mostre o jogo funcionando e o código explicado; não
  precisa ser um take único.
