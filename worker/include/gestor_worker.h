#ifndef GESTOR_WORKER_H_
#define GESTOR_WORKER_H_

#include "../../utils/include/utils.h"

//==============================
//== ARCHIVO DE CONFIGURACION ==
//==============================
extern int fd_conexion_master;
extern int fd_conexion_storage;

extern char* ip_master;
extern char* puerto_master;
extern char* ip_storage;
extern char* puerto_storage;
extern int tam_memoria;
extern int retardo_memoria;
extern char* algoritmo_reemplazo;
extern char* path_query;

extern t_log_level log_level;
extern t_log* worker_logger;
extern t_config* worker_config;
extern char* worker_id;
extern char* archivo_config;

extern t_list* instrucciones;
extern int pc; 
extern int current_query_id;
extern int tamano_pagina;
extern int tam_pagina;
extern int fs_size;

//=================
//== ESTRUCTURAS ==
//=================
typedef struct {
    int query_id;
    int pc;
    bool interrupcion; 
    t_list* instrucciones;
} t_query_context;

extern t_query_context* contexto;

#endif