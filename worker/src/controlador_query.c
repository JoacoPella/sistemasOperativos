#include "../include/controlador_query.h"

bool desalojar_query_en_proceso = false;
bool query_cancelada = false;
void manejar_desalojo_query(int fd_master)
{
    if (contexto != NULL)
    {
        if (query_cancelada)
        {
            // Caso QUERY_DOWN: Cancelación total
            log_info(worker_logger, "## Query %d: Finalizada por pedido del Master (QUERY_DOWN)", contexto->query_id);

            // Avisar al Master para que salga de su 'recv' bloqueante
            enviar_operacion(fd_master, QUERY_DOWN);
            enviar_entero(fd_master, worker_logger, contexto->query_id);

            // Resetear bandera
            query_cancelada = false;
        }
        else
        {
            // Caso DESALOJAR_QUERY: Context Switch normal
            log_info(worker_logger, "## Query %d: Desalojada por pedido del Master", contexto->query_id);
            realizar_flush_completo_memoria();

            contexto->interrupcion = true;
            enviar_operacion(fd_master, DESALOJO_PC);
            enviar_entero(fd_master, worker_logger, contexto->query_id);
            enviar_entero(fd_master, worker_logger, contexto->pc);
        }

        desalojar_query_en_proceso = false;
        // ---------------------------
    }
    else
    {
        log_warning(worker_logger, "No se encontró Query en ejecución");
    }
}
