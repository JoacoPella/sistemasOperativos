#ifndef ATENDER_WORKER_STORAGE_H
#define ATENDER_WORKER_STORAGE_H

#include "gestor_storage.h"

/*
 * Hilo que simula el comportamiento de Storage frente a un Worker conectado.
 * Argumento: puntero a int (fd) asignado dinámicamente por el creador del hilo.
 * Retorna: NULL al finalizar (pthread_exit).
 */
void* atender_worker_storage(void* arg);

#endif 