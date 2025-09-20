#ifndef GESTOR_QUERY_H
#define GESTOR_QUERY_H

#include "gestor_master.h"
#include "gestor_colas.h"

typedef enum {
    READY,
    EXEC,
    EXIT
} estado_query_t;

typedef struct {
    int id;
    char* path;
    int prioridad;
    int fd_query_control;
    estado_query_t estado;
    int id_worker_asignado;
    pthread_mutex_t mutex_interno;
} query_t;

int id_query_global;
pthread_mutex_t mutex_id_query = PTHREAD_MUTEX_INITIALIZER;

t_lista* cola_querys;

int obtener_nuevo_id(); // Prototipo para la función que genera IDs únicos
query_t* iniciarQuery(char* path, int prioridad, int fd_query_control);
void destruirQuery(query_t* query);
void cambiarEstadoQuery(query_t* query, estado_query_t nuevo_estado);
void asignarWorkerAQuery(query_t* query, int id_worker);

#endif // GESTOR_QUERY_H