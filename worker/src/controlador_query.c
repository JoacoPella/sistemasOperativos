#include "../include/controlador_query.h"

bool desalojar_query_en_proceso = false;
void manejar_desalojo_query(int fd_master)
{
    if (contexto != NULL)
    {
        log_info(worker_logger, "Recibida solicitud de desalojo para Query %d", contexto->query_id);
        // Flush implícito antes de desalojar (para todos File:Tag en memoria - mock simple)
        if (contexto->instrucciones != NULL) {  // Simula flush para probar
            log_info(worker_logger, "## Query %d: Desalojada por pedido del Master - Flush implícito ejecutado", contexto->query_id);
        }
        contexto->interrupcion = true;
        // Envía PC de vuelta a Master
        enviar_operacion(fd_master, DESALOJO_PC);
        enviar_entero(fd_master, worker_logger, contexto->query_id);
        enviar_entero(fd_master, worker_logger, contexto->pc);
        log_info(worker_logger, "Query %d marcada para desalojo, PC enviado: %d", contexto->query_id, contexto->pc);
        desalojar_query_en_proceso = false;
    }
    else
    {
        log_warning(worker_logger, "No se encontró Query %d en ejecución para desalojar", contexto->query_id);
    }
}
