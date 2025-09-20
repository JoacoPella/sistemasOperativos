#include "../include/planificador.h"

static pthread_t hilo_planificador;
static bool planificador_activo = true;
sem_t sem_replanificar;

void* ciclo_planificador(void* arg) {
    sem_init(&sem_replanificar, 0, 0);
    log_info(master_logger, "entro al ciclo de plnaificacion");
    while (planificador_activo) {
        // deberia poner un semaforo para bloquear hasta que haya algo en READY o un worker libre
        sem_wait(&sem_replanificar);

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

        // lógica para notificar al worker e iniciar la ejecución
        asignar_query_a_worker(worker, query->id);

        // TODO: Notificar asignación
        notificar_asignacion_a_worker(worker, query);
        
        log_info(master_logger, "Asignando Worker %d a Query %d", worker->id, query->id);
        
        // 4. Crear hilo para gestionar la ejecución (Master-QueryControl-Worker)
        datos_ejecucion_t* datos = crear_datos_para_ejecucion(query, worker, &sem_replanificar);
        
        pthread_t hilo_gestion;
        pthread_create(&hilo_gestion, NULL, gestionar_QueryControl_Worker, datos);
        pthread_detach(hilo_gestion); // Desvincular el hilo para que se limpie solo al terminar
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

datos_ejecucion_t* crear_datos_para_ejecucion(query_t* query, worker_t* worker, sem_t* sem_replanificar) {
    datos_ejecucion_t* datos = malloc(sizeof(datos_ejecucion_t));
    datos->query = query;
    datos->worker = worker;
    datos->sem_replanificar = sem_replanificar;
    return datos;
}