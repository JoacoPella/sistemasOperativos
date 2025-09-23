#ifndef GESTOR_STORAGE_H_
#define GESTOR_STORAGE_H_

#include "../../utils/include/utils.h"

//==============================
//== ARCHIVO DE CONFIGURACION ==
//==============================
extern char* puerto_storage;
extern char* fresh_start;
extern char* punto_montaje;
extern int retardo_operacion;
extern int retardo_acceso_bloque;

extern int fs_size;
extern int block_size;


extern t_log_level log_level;
extern t_log* storage_logger;
extern t_config* storage_config;
extern int socket_servidor;

#endif