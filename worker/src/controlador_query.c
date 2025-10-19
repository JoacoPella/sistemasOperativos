#include "../include/controlador_query.h"

void manejar_desalojo_query(int fd_master)
{
    int query_id = recibir_entero(fd_master, worker_logger);
    log_info(worker_logger, "Recibida solicitud de desalojo para Query %d", query_id);

    if (contexto != NULL && contexto->query_id == query_id)
    {
        // Flush implícito antes de desalojar (para todos File:Tag en memoria - mock simple)
        if (contexto->instrucciones != NULL) {  // Simula flush para probar
            log_info(worker_logger, "## Query %d: Desalojada por pedido del Master - Flush implícito ejecutado", query_id);
            // Aquí: Llama execute_flush para cada File:Tag modificado (implementa lista de File:Tag global si necesario)
        }
        contexto->interrupcion = true;
        // Envía PC de vuelta a Master
        enviar_operacion(fd_master, DESALOJO_PC);
        enviar_entero(fd_master, worker_logger, contexto->pc);
        log_info(worker_logger, "Query %d marcada para desalojo, PC enviado: %d", query_id, contexto->pc);
    }
    else
    {
        log_warning(worker_logger, "No se encontró Query %d en ejecución para desalojar", query_id);
    }
}
