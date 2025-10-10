#ifndef MAIN_H_
#define MAIN_H_

#include "inicializar_worker.h"
<<<<<<< HEAD
// Definición de variables globales declaradas en gestor_worker.h
int tam_pagina;
int fs_size;
t_list* instrucciones;
int pc;
int current_query_id;
=======
#include "controlador_query.h"

>>>>>>> worker-cpu
//==============================
//== ARCHIVO DE CONFIGURACION ==
//==============================
int fd_conexion_master;
int fd_conexion_storage;

char* ip_master;
char* puerto_master;
char* ip_storage;
char* puerto_storage;
int tam_memoria;
int retardo_memoria;
char* algoritmo_reemplazo;
char* path_query;

t_log_level log_level;
t_log* worker_logger;
t_config* worker_config;
char* worker_id;
char* archivo_config;

t_list* instrucciones;
int pc; 
int current_query_id;
t_query_context* contexto;
int tam_pagina;
int fs_size;

#endif