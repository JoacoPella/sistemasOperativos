#include "../include/instrucciones_worker.h"

void execute_create(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción CREATE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar comunicación con Storage para CREATE
}

void execute_truncate(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción TRUNCATE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar comunicación con Storage para TRUNCATE
}

void execute_write(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción WRITE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar lógica de WRITE con Memoria Interna y Storage
}

void execute_read(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción READ ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar lógica de READ con Memoria Interna y Storage
}

void execute_tag(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción TAG ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar comunicación con Storage para TAG
}

void execute_commit(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción COMMIT ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Ejecutar FLUSH implícito y luego COMMIT con Storage
}

void execute_flush(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción FLUSH ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar lógica de FLUSH (enviar páginas modificadas a Storage)
}

void execute_delete(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción DELETE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // TODO: Implementar DELETE con Storage y liberar marcos de memoria
}

void execute_end_op(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instrucción END ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
    // Aquí se puede hacer limpieza o notificar al Master (ya se hace en el ciclo)
}