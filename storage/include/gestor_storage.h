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
extern t_config* superblock_config;
extern int socket_servidor;

extern int fs_size;
extern int block_size;

//==============================
//==== ESTRUCTURAS DE DATOS ====
//==============================
// Estructura genérica para File:Tag
typedef struct {
    char* file_name;
    char* tag_name;
} t_file_tag;

// Para CREATE_FILE y TRUNCATE_FILE
typedef struct {
    t_file_tag file_tag;
    uint32_t size;  // Tamaño en bytes (para TRUNCATE)
} t_create_truncate_req;

// Para WRITE_BLOCK_STORAGE y FLUSH_BLOCK_STORAGE
typedef struct {
    t_file_tag file_tag;
    uint32_t block_number;  // Número de bloque/página
    void* content;          // Contenido del bloque (tamaño fijo: BLOCK_SIZE)
    uint32_t content_size;  // Debe ser BLOCK_SIZE
} t_write_flush_req;

// Para READ_BLOCK_STORAGE
typedef struct {
    t_file_tag file_tag;
    uint32_t block_number;
    uint32_t size;  // Tamaño a leer (puede ser parcial, pero típicamente BLOCK_SIZE)
} t_read_req;

// Para TAG_FILE
typedef struct {
    t_file_tag origen;
    t_file_tag destino;
} t_tag_req;

// Para COMMIT_TAG y DELETE_TAG
typedef struct {
    t_file_tag file_tag;
} t_commit_delete_req;


#endif