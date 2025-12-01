#include "../include/controlador_query.h"

// bool desalojar_query_en_proceso = false;
// bool query_cancelada = false;

void manejar_interrupcion_query(int fd_master)
{
    if (contexto->interrupcion == CANCELACION)
    {
        log_info(worker_logger, "## Query %d: Finalizada por pedido del Master (QUERY_DOWN)", contexto->query_id);
        enviar_operacion(fd_master, QUERY_DOWN);
        enviar_entero(fd_master, worker_logger, contexto->query_id);
    }
    if (contexto->interrupcion == DESALOJO)
    {
        log_info(worker_logger, "## Query %d: Desalojada por pedido del Master", contexto->query_id);
        realizar_flush_completo_memoria();
        enviar_operacion(fd_master, DESALOJO_PC);
        enviar_entero(fd_master, worker_logger, contexto->query_id);
        enviar_entero(fd_master, worker_logger, contexto->pc);
    }
    else
        log_info(worker_logger, "La query ya no tiene contexto activo para desalojar.");
}
