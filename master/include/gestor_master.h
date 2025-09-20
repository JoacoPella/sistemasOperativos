#ifndef GESTOR_MASTER_H_
#define GESTOR_MASTER_H_

#include "../../utils/include/utils.h"

//==============================
//== ARCHIVO DE CONFIGURACION ==
//==============================
extern char* puerto_escucha;
extern char* algoritmo_planificacion;
extern int tiempo_again;

extern t_log_level log_level;
extern t_log* master_logger;
extern t_config* master_config;

extern int fd_escucha;
extern int fd_cliente_query_control;
extern int fd_cliente_worker;

//==============================
// ===== Lista ===============
//==============================

typedef struct {
    t_list* lista;
    pthread_mutex_t mutex;
} t_lista;

//==============================
// == Query Control ==
//==============================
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

extern t_lista* cola_querys;
extern int id_query_global;
extern pthread_mutex_t mutex_id_query;


#endif