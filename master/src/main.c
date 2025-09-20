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

void test_planificacion_ejecucion() {
    int cantidad_workers = 5;
    int cantidad_queries = 8;

    // Crear varios workers
    for (int i = 1; i <= cantidad_workers; i++) {
        crear_worker(i, 100 + i); // id, fd dummy
    }

    // Crear varias queries con distintas prioridades
    for (int i = 1; i <= cantidad_queries; i++) {
        int prioridad = i % 3; // Prioridades 0, 1, 2
        crear_query("ruta/al/archivo", prioridad, 10 + i); // path, prioridad, fd_query_control dummy
    }

    // Hacer tantos sem_post como queries para asegurar que el planificador despierte
    for (int i = 0; i < cantidad_queries; i++) {
        sem_post(&sem_replanificar);
    }

    iniciar_planificador();
}