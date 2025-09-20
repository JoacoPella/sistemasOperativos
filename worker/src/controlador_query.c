#include "../include/controlador_query.h"

// Maneja la recepción y ejecución de una Query enviada por Master
void manejar_ejecucion_query(int fd_master)
{
    // 1. Recibir datos de la Query desde Master
    int query_id = recibir_entero(fd_master, worker_logger);
    char* relative_path = recibir_string(fd_master, worker_logger);
    int pc_inicial = recibir_entero(fd_master, worker_logger);

    // 2. Construir path completo de la Query
    char* full_path = string_new();
    string_append_with_format(&full_path, "%s/%s", path_query, relative_path);

    log_info(worker_logger, "Recibida Query %d con path %s y PC inicial %d", query_id, full_path, pc_inicial);

    // 3. Inicializar contexto global con la Query
    inicializar_contexto(query_id, pc_inicial, full_path);

    // 4. Validar que se cargaron instrucciones
    if (contexto == NULL || contexto->instrucciones == NULL || list_is_empty(contexto->instrucciones))
    {
        log_error(worker_logger, "No se pudo inicializar contexto para Query %d", query_id);
        free(full_path);
        free(relative_path);
        return;
    }

    // 5. Ejecutar ciclo de instrucciones
    run_query_cycle();

    // 6. Liberar recursos
    for (int i = 0; i < list_size(contexto->instrucciones); i++)
        free(list_get(contexto->instrucciones, i));
    list_destroy(contexto->instrucciones);
    free(contexto);
    contexto = NULL;

    free(full_path);
    free(relative_path);
}

// Maneja la interrupción/desalojo de la Query en ejecución
void manejar_desalojo_query(int fd_master)
{
    // 1. Recibir el ID de la Query a desalojar (si es necesario)
    int query_id = recibir_entero(fd_master, worker_logger);

    log_info(worker_logger, "Recibida solicitud de desalojo para Query %d", query_id);

    // 2. Verificar si la Query actual es la que debe desalojarse
    if (contexto != NULL && contexto->query_id == query_id)
    {
        // 3. Marcar interrupción para que el ciclo termine
        contexto->interrupcion = true;
        log_info(worker_logger, "Query %d marcada para desalojo", query_id);
    }
    else
    {
        log_warning(worker_logger, "No se encontró Query %d en ejecución para desalojar", query_id);
    }

    // 4. Opcional: enviar confirmación al Master
    // enviar_operacion(fd_master, DESALOJO_CONFIRMADO);
}
