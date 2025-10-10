#ifndef INSTRUCCIONES_WORKER_H_
#define INSTRUCCIONES_WORKER_H_

#include "gestor_worker.h"
#include "memoria_interna.h"
#include "query_interpreter.h"

//===========================
//==== HEADERS FUNCIONES ====
//===========================
void execute_create(char **params, int param_count);
void execute_truncate(char **params, int param_count);
void execute_write(char **params, int param_count);
void execute_read(char **params, int param_count);
void execute_tag(char **params, int param_count);
void execute_commit(char **params, int param_count);
void execute_flush(char **params, int param_count);
void execute_delete(char **params, int param_count);
void execute_end_op(char **params, int param_count);
//static void parse_file_tag(const char* file_tag_str, char** file, char** tag);

#endif