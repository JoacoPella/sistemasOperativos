#ifndef MAIN_H_
#define MAIN_H_

#include "inicializar_storage.h"

//==============================
//== ARCHIVO DE CONFIGURACION ==
//==============================
char* puerto_storage;
char* fresh_start;
char* punto_montaje;
int retardo_operacion;
int retardo_acceso_bloque;

t_log_level log_level;
t_log* storage_logger;
t_config* storage_config;
t_config* superblock_config;
int socket_servidor;

int fs_size;
int block_size;

#endif