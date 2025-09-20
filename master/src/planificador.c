#include "../include/planificador.h"

static pthread_t hilo_planificador;
static bool planificador_activo = true;
sem_t sem_replanificar;

void* ciclo_planificador(void* arg) {
     while (planificador_activo) {
        // deberia poner un semaforo para bloquear hasta que haya algo en READY o un worker libre
        // sem_wait(&sem_replanificar);

        // 1. Buscar queries en READY
        query_t* query = buscar_query_ready();
        if (query == NULL) {
            log_info(master_logger, "No hay queries en estado READY");
            continue;
        }

        // 2. Buscar workers libres
        worker_t* worker = buscar_worker_libre();
        if (worker == NULL) {
            log_info(master_logger, "No hay workers libres");
            continue;
        }

        // 3. Asignar worker a query y cambiar estado a EXEC
        asignar_worker_a_query(query, worker->id);
        cambiar_estado_query(query, EXEC);

        // lógica para notificar al worker e iniciar la ejecución
        cambiar_estado_worker(worker, WORKER_OCUPADO);
        asignar_query_a_worker(worker, query->id);

        // TODO: Notificar asignación
        // ---
        
        log_info(master_logger, "Asignando Worker %d a Query %d", worker->id, query->id);
        
        // 4. Crear hilo para gestionar la ejecución (Master-QueryControl-Worker)
        // TODO: implementar la creación del hilo de gestión
        // pthread_create(&hilo_planificador, NULL, gestionar_QueryControl_Worker, NULL);
    }
    return NULL;
}

void iniciar_planificador() {
    planificador_activo = true;
    pthread_create(&hilo_planificador, NULL, ciclo_planificador, NULL);
}

void detener_planificador() {
    planificador_activo = false;
    pthread_join(hilo_planificador, NULL);
}