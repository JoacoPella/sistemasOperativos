#include "../include/main.h"

void test_planificacion_simple();
void test_planificacion_ejecucion();

int main(int argc, char* argv[]) {

    inicializar_master();

    test_planificacion_ejecucion();

    terminar_programa();

    return 0;
}

void test_planificacion_simple() {

    // Crear un worker de prueba
    crear_worker(1, 100); // id=1, fd=100 (dummy)
    
    // Crear una query de prueba
    crear_query("ruta/al/archivo", 2, 10); // path, prioridad, fd_query_control

    // Simular ciclo de planificación
    worker_t* worker_libre = buscar_worker_libre();
    query_t* query_ready = buscar_query_ready();

    if (worker_libre && query_ready) {
        // Asignaciones
        asignar_worker_a_query(query_ready, worker_libre->id);
        asignar_query_a_worker(worker_libre, query_ready->id);

        log_info(master_logger, "Test: Worker %d asignado a Query %d", worker_libre->id, query_ready->id);
    } else {
        log_info(master_logger, "Test: No se pudo asignar worker o query");
    }

}

void test_planificacion_ejecucion(){

    // Crear un worker de prueba
    crear_worker(1, 100); // id=1, fd=100 (dummy)
    
    // Crear una query de prueba
    crear_query("ruta/al/archivo", 2, 10); // path, prioridad, fd_query_control

    sem_post(&sem_replanificar);

    iniciar_planificador();
}