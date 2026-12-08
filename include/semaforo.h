#ifndef SEMAFORO_H
#define SEMAFORO_H

/*
 * Camada portável de semáforos contadores.
 *
 * No Linux (e demais sistemas com semáforos POSIX completos) cada função
 * é só um repasse direto para sem_init/sem_wait/sem_timedwait/... — ou
 * seja, o jogo continua usando semáforos POSIX de verdade.
 *
 * No macOS os semáforos POSIX sem nome não existem (sem_init retorna -1
 * com ENOSYS) e sem_timedwait nem é declarada. Lá o semáforo é
 * implementado com um contador protegido por um mutex e uma variável de
 * condição, com exatamente a mesma semântica.
 *
 * Todas as funções retornam 0 em caso de sucesso e -1 em caso de falha,
 * com errno preenchido (EAGAIN em semaforo_tentar, ETIMEDOUT em
 * semaforo_esperar_ate), assim como as funções sem_* originais.
 */

#include <time.h>

#if defined(__APPLE__)
#include <pthread.h>

typedef struct {
  pthread_mutex_t mutex;
  pthread_cond_t cond;
  unsigned int valor;
} semaforo_t;
#else
#include <semaphore.h>

typedef sem_t semaforo_t;
#endif

int semaforo_iniciar(semaforo_t *sem, unsigned int valor_inicial);
int semaforo_destruir(semaforo_t *sem);

/* Bloqueia até o contador ser positivo e então o decrementa (sem_wait). */
int semaforo_esperar(semaforo_t *sem);

/* Igual a semaforo_esperar, mas sem bloquear (sem_trywait). */
int semaforo_tentar(semaforo_t *sem);

/* Igual a semaforo_esperar, mas desiste quando o instante absoluto
 * 'prazo' (medido em CLOCK_REALTIME) passar (sem_timedwait). */
int semaforo_esperar_ate(semaforo_t *sem, const struct timespec *prazo);

/* Incrementa o contador e acorda uma thread que esteja esperando (sem_post). */
int semaforo_sinalizar(semaforo_t *sem);

#endif
