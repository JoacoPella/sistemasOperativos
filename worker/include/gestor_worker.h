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

t_list* instrucciones;
int pc; 
int current_query_id;
//=========================
//== ENUM INSTRUCCIONES  ==
//=========================
typedef enum {
    CREATE, 
    TRUNCATE, 
    WRITE, 
    READ, 
    TAG, 
    COMMIT, 
    FLUSH, 
    DELETE, 
    END_OP, 
    INVALID
} t_opcode;

#endif