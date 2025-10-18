#ifndef UTILS_H_
#define UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <readline/readline.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <commons/collections/queue.h> 
#include <commons/collections/list.h>
#include <math.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <fcntl.h>


//=================
//==== OP CODE ====
//=================
typedef enum
{
    HANDSHAKE,
    HANDSHAKE_QUERY_CONTROL,
    HANDSHAKE_MASTER,
    HANDSHAKE_WORKER,
    HANDSHAKE_STORAGE,
    HANDSHAKE_OK,
    HANDSHAKE_ERROR,


    // Master - Query Control
    WORKER_DOWN,    // Notifica que el worker se desconecto
    READ,         // Solicita la lectura de datos
    
    // Master - Worker
    ASIGNACION_QUERY,   // Master notifica al Worker la asignacion de una query
    QUERY_DOWN,         // Notifica que Query Control se desconecto
    END                 // Worker da por finalizada la Query
}op_code;

//===========================
//==== HEADERS FUNCIONES ====
//===========================
t_log_level parse_log_level(const char* log_level_str);
int crear_conexion(char *ip, char *puerto);
int iniciar_servidor(char *puerto, t_log *un_log, char *msj_server);
int esperar_cliente(int socket_servidor, t_log *un_log, char *mensaje);
int recibir_operacion(int socket_cliente);
void enviar_operacion(int socket_fd, int cod_op);
int recibir_entero(int socket_fd, t_log* logger);
void enviar_entero(int socket_fd, t_log* logger, int valor);
void liberar_conexion(int socket_cliente);
char* recibir_string(int socket_fd, t_log* logger);
void enviar_string(int socket_fd, t_log* logger, char* string);
void protocolo_handshake_servidor(int socket);

#endif