#include "../include/gestor_ejecucion.h"

void* gestionar_QueryControl_Worker(void* args) {
    datos_ejecucion_t* datos = (datos_ejecucion_t*)args;
    query_t* query = datos->query;
    worker_t* worker = datos->worker;

    int fd_worker = worker->fd;
    int fd_query_control = query->fd_query_control;

    free(datos); // Liberar la estructura auxiliar

    bool finalizar = false;
    while (!finalizar) {
        // int op = recibir_operacion(fd_worker);
        (void) fd_worker;
        int op = END; // Simulación para este ejemplo

        switch (op) {
            case END: {
                // Query finalizada correctamente
                // avisar a Query Control que termino la ejecucion
                // enviar_operacion(fd_query_control, END);
                (void) fd_query_control;
                log_info(master_logger, "## Se terminó la Query %d en el Worker %d", query->id, worker->id);
                finalizar = true;
                break;
            }
            // caso que se desconecte el worker
            case -1: {
                int WorkerId = worker->id;
                // TODO: avisar a Query Control que hubo un error
                cambiar_estado_query(query, EXIT);
                // enviar_operacion(fd_query_control, WORKER_DOWN);
                (void) fd_query_control;
                
                // eliminar al worker de la lista de workers
                eliminar_worker_por_id(worker->id);
                log_info(master_logger, "## Se desconecta el Worker %d - Se finaliza la Query %d - Cantidad total de Workers: %d", WorkerId, query->id, obtener_cantidad_workers());
                finalizar = true;
                return NULL; // termina el hilo 
                break;
            }
            default:

                log_warning(master_logger, "Operación <%d> desconocida recibida del Worker %d", op, worker->id);
                break;
        }
    }

    // Cambiar estados y liberar recursos
    cambiar_estado_query(query, EXIT);
    liberar_worker(worker);
    sem_post(&sem_replanificar); // Notificar al planificador que hay un worker libre
    pthread_exit(NULL);
}