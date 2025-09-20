#include "../include/gestor_ejecucion.h"

void* gestionar_QueryControl_Worker(void* args) {
    datos_ejecucion_t* datos = (datos_ejecucion_t*)args;
    query_t* query = datos->query;
    worker_t* worker = datos->worker;
    sem_t* sem_replanificar = datos->sem_replanificar;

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
            default:

                log_warning(master_logger, "Operación <%d> desconocida recibida del Worker %d", op, worker->id);
                break;
        }
    }

    // Cambiar estados y liberar recursos
    cambiar_estado_query(query, EXIT);
    liberar_worker(worker);
    sem_post(sem_replanificar); // Notificar al planificador que hay un worker libre
    free(datos); // Liberar la estructura auxiliar
    pthread_exit(NULL);
}