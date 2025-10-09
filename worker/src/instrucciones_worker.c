#include "../include/instrucciones_worker.h"

void execute_create(char **params, int param_count)
{
    if (param_count != 1)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para CREATE", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    enviar_solicitud_a_storage(fd_conexion_storage, CREATE_FILE, file_tag);
    log_info(worker_logger, "##%d - Instruccion CREATE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_truncate(char **params, int param_count)
{
    if (param_count != 2)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para TRUNCATE", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    int nuevo_tamanio = atoi(params[1]);
    if (nuevo_tamanio % tamanio_bloque != 0)
    {
        log_warning(worker_logger, "##%d - Advertencia: Tamaño no multiplo de bloque, ajustando", contexto->query_id);
        nuevo_tamanio = (nuevo_tamanio / tamanio_bloque) * tamanio_bloque;
    }
    enviar_solicitud_a_storage(fd_conexion_storage, TRUNCATE_FILE, file_tag, nuevo_tamanio);
    if (nuevo_tamanio < obtener_tamanio_actual(file_tag))
    {
        liberar_paginas_excedentes(file_tag, nuevo_tamanio);
    }
    log_info(worker_logger, "##%d - Instruccion TRUNCATE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_write(char **params, int param_count)
{
    if (param_count != 3)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para WRITE", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    int direccion_base = atoi(params[1]);
    char *contenido = params[2];
    int dir_fisica = mapear_direccion_fisica(file_tag, direccion_base);
    if (dir_fisica == -1)
    {
        solicitar_pagina_a_storage(file_tag, direccion_base);
        dir_fisica = mapear_direccion_fisica(file_tag, direccion_base);
    }
    memcpy(memoria_interna + dir_fisica, contenido, strlen(contenido));
    marcar_pagina_modificada(file_tag, direccion_base);
    log_info(worker_logger, "##%d - Instruccion WRITE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_read(char **params, int param_count)
{
    if (param_count != 3)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para READ", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    int direccion_base = atoi(params[1]);
    int tamanio = atoi(params[2]);
    int dir_fisica = mapear_direccion_fisica(file_tag, direccion_base);
    if (dir_fisica == -1)
    {
        solicitar_pagina_a_storage(file_tag, direccion_base);
        dir_fisica = mapear_direccion_fisica(file_tag, direccion_base);
    }
    char *datos = malloc(tamanio + 1);
    memcpy(datos, memoria_interna + dir_fisica, tamanio);
    datos[tamanio] = '\0';
    enviar_a_master(socket_master, datos, tamanio);
    free(datos);
    log_info(worker_logger, "##%d - Instruccion READ ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_tag(char **params, int param_count)
{
    if (param_count != 2)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para TAG", contexto->query_id);
        return;
    }
    char *origen = params[0];
    char *destino = params[1];
    enviar_solicitud_a_storage(fd_conexion_storage, TAG_FILE, origen, destino);
    log_info(worker_logger, "##%d - Instruccion TAG ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_commit(char **params, int param_count)
{
    if (param_count != 1)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para COMMIT", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    execute_flush(params, param_count);
    enviar_solicitud_a_storage(fd_conexion_storage, COMMIT_TAG, file_tag);
    log_info(worker_logger, "##%d - Instruccion COMMIT ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_flush(char **params, int param_count)
{
    if (param_count != 1)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para FLUSH", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    t_list *paginas_modificadas = obtener_paginas_modificadas(file_tag);
    for (int i = 0; i < list_size(paginas_modificadas); i++)
    {
        t_pagina *pagina = list_get(paginas_modificadas, i);
        enviar_pagina_a_storage(fd_conexion_storage, file_tag, pagina->dir_fisica);
        resetear_bit_modificado(pagina);
    }
    list_destroy(paginas_modificadas);
    log_info(worker_logger, "##%d - Instruccion FLUSH ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_delete(char **params, int param_count)
{
    if (param_count != 1)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para DELETE", contexto->query_id);
        return;
    }
    char *file_tag = params[0];
    enviar_solicitud_a_storage(fd_conexion_storage, DELETE_TAG, file_tag);
    liberar_marcos_memoria(file_tag);
    eliminar_tabla_paginas(file_tag);
    log_info(worker_logger, "##%d - Instruccion DELETE ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}

void execute_end_op(char **params, int param_count)
{
    if (param_count != 0)
    {
        log_error(worker_logger, "##%d - Error: Parametros invalidos para END", contexto->query_id);
        return;
    }
    log_info(worker_logger, "##%d - Instruccion END ejecutada", contexto->query_id);
    usleep(retardo_memoria * 1000);
}