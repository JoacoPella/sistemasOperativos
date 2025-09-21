#include "../include/atender_worker.h"

void* atender_worker(void* args) {
    worker_t* worker = (worker_t*)args;
    int fd_worker = worker->fd;
    int queryId;

    while (1) {
        // int op = recibir_operacion(fd_worker);
        (void) fd_worker;
        int op = END; // Simulación para este ejemplo

        switch (op) {
            case END: {
                // Query finalizada correctamente
                int id_query_finalizada = recibir_entero(fd_worker, master_logger);
                query_t* query = buscar_y_remover_query_por_id(cola_exec, id_query_finalizada);

                if (query) {
                    log_info(master_logger, "## Se terminó la Query %d en el Worker %d", query->id, worker->id);
                    cambiar_estado_query(query, EXIT);
                    enviar_operacion(query->fd_query_control, END);
                }

                liberar_worker(worker);
                sem_post(&sem_replanificar);
                break;
            }
            case QUERY_DOWN: {
                int id_query = recibir_entero(fd_worker, master_logger);

                // Remover la query de la cola de ejecución
                query_t* query = buscar_y_remover_query_por_id(cola_exec, id_query);

                if (query) {
                    cambiar_estado_query(query, EXIT);

                    // Remover la query de la lista global para actualizar el grado de multiprocesamiento
                    eliminar_query_por_id(id_query);

                    log_info(master_logger, "## Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d",
                        query->id, query->prioridad, obtener_cantidad_querys());

                    destruir_query(query);
                } else {
                    log_error(master_logger, "No se encontró la Query %d en EXEC para liberar tras QUERY_DOWN", id_query);
                }

                liberar_worker(worker);
                sem_post(&sem_replanificar);
                break;
            }
            case -1: {
                // Desconexión del Worker
                int id_query = worker->query_asignada;
                log_info(master_logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", 
                    worker->id, id_query, obtener_cantidad_workers() - 1);

                // Si estaba ejecutando una query, finalizarla con error y avisar a Query Control
                if (id_query != -1) {
                    query_t* query = buscar_y_remover_query_por_id(cola_exec, id_query);
                    if (query) {
                        cambiar_estado_query(query, EXIT);
                        enviar_operacion(query->fd_query_control, WORKER_DOWN);
                    }
                }

                eliminar_worker_por_id(worker->id);
                sem_post(&sem_replanificar); // Puede haber un worker menos, replanificar
                break;
            }
            default:

                log_warning(master_logger, "Operación <%d> desconocida recibida del Worker %d", op, worker->id);
                break;
        }
    }
    pthread_exit(NULL);
}