#include "../include/planner.h"

void *atender_worker(void *arg)
{
    int fd_worker = *((int *)arg);
    free(arg);

    while (1)
    {
        op_code op = recibir_operacion(fd_worker);
        if (op <= 0)
        {
            log_error(master_logger, "Worker desconectado (fd: %d)", fd_worker);
            list_remove_element(lista_workers, (void *)(intptr_t)fd_worker);
            break;
        }
        // Manejar respuestas (ej: fin en Paso 3)
    }
    close(fd_worker);
    return NULL;
}

void asignar_query_a_worker(int query_id, char *relative_path, int pc)
{
    if (list_is_empty(lista_workers))
    {
        log_warning(master_logger, "No hay Workers disponibles");
        return;
    }
    int fd_worker = (int)(intptr_t)list_get(lista_workers, 0); // FIFO simple

    enviar_operacion(fd_worker, ASIGNAR_QUERY);
    enviar_entero(fd_worker, master_logger, query_id);
    enviar_string(fd_worker, master_logger, relative_path);
    enviar_entero(fd_worker, master_logger, pc);

    log_info(master_logger, "Asignada Query %d a Worker (fd: %d)", query_id, fd_worker);
}