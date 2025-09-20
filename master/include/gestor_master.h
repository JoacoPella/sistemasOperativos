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
// == Colas de procesos ==
//==============================
extern t_lista* cola_querys;


#endif