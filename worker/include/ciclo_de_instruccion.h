#ifndef CICLO_DE_INSTRUCCION_H_
#define CICLO_DE_INSTRUCCION_H_

#include "gestor_worker.h"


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

//===========================
//==== HEADERS FUNCIONES ====
//===========================
t_list* cargar_instrucciones(char* full_path);
t_opcode parse_opcode(char* linea);
char** parse_params(char* linea, int* param_count);
void execute_create(char** params, int param_count);
void execute_truncate(char **params, int param_count);
void execute_write(char **params, int param_count);
void execute_read(char **params, int param_count);
void execute_tag(char **params, int param_count);
void execute_commit(char **params, int param_count);
void execute_flush(char **params, int param_count);
void execute_delete(char **params, int param_count);
void execute_end_op(char** params, int param_count);
void run_query_cycle();

#endif