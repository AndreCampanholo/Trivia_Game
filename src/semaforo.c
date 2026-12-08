#define _POSIX_C_SOURCE 200809L

#include <errno.h>

#include "semaforo.h"

#if defined(__APPLE__)

/* ---------------- macOS: mutex + variável de condição ---------------- */

int semaforo_iniciar(semaforo_t *sem, unsigned int valor_inicial) {
  int erro = pthread_mutex_init(&sem->mutex, NULL);
  if (erro != 0) { errno = erro; return -1; }

  erro = pthread_cond_init(&sem->cond, NULL);
  if (erro != 0) {
    pthread_mutex_destroy(&sem->mutex);
    errno = erro;
    return -1;
  }

  sem->valor = valor_inicial;
  return 0;
}

int semaforo_destruir(semaforo_t *sem) {
  pthread_cond_destroy(&sem->cond);
  pthread_mutex_destroy(&sem->mutex);
  return 0;
}

int semaforo_esperar(semaforo_t *sem) {
  pthread_mutex_lock(&sem->mutex);
  // O laço protege contra despertares espúrios da variável de condição.
  while (sem->valor == 0) {
    pthread_cond_wait(&sem->cond, &sem->mutex);
  }
  sem->valor--;
  pthread_mutex_unlock(&sem->mutex);
  return 0;
}

int semaforo_tentar(semaforo_t *sem) {
  int resultado = -1;
  pthread_mutex_lock(&sem->mutex);
  if (sem->valor > 0) {
    sem->valor--;
    resultado = 0;
  }
  pthread_mutex_unlock(&sem->mutex);
  if (resultado != 0) errno = EAGAIN;
  return resultado;
}

int semaforo_esperar_ate(semaforo_t *sem, const struct timespec *prazo) {
  int erro = 0;
  pthread_mutex_lock(&sem->mutex);
  // pthread_cond_timedwait usa CLOCK_REALTIME por padrão, o mesmo relógio
  // que sem_timedwait usa para interpretar 'prazo'.
  while (sem->valor == 0 && erro == 0) {
    erro = pthread_cond_timedwait(&sem->cond, &sem->mutex, prazo);
  }
  // Mesmo após ETIMEDOUT o sinal pode ter chegado no último instante.
  if (sem->valor > 0) {
    sem->valor--;
    erro = 0;
  }
  pthread_mutex_unlock(&sem->mutex);
  if (erro != 0) { errno = erro; return -1; }
  return 0;
}

int semaforo_sinalizar(semaforo_t *sem) {
  pthread_mutex_lock(&sem->mutex);
  sem->valor++;
  pthread_cond_signal(&sem->cond);
  pthread_mutex_unlock(&sem->mutex);
  return 0;
}

#else

/* ---------------- Linux e afins: semáforos POSIX nativos ---------------- */

int semaforo_iniciar(semaforo_t *sem, unsigned int valor_inicial) {
  return sem_init(sem, 0, valor_inicial);
}

int semaforo_destruir(semaforo_t *sem) {
  return sem_destroy(sem);
}

int semaforo_esperar(semaforo_t *sem) {
  return sem_wait(sem);
}

int semaforo_tentar(semaforo_t *sem) {
  return sem_trywait(sem);
}

int semaforo_esperar_ate(semaforo_t *sem, const struct timespec *prazo) {
  return sem_timedwait(sem, prazo);
}

int semaforo_sinalizar(semaforo_t *sem) {
  return sem_post(sem);
}

#endif
