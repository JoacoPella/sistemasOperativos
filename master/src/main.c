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

void test_stress_fifo() {
    int cantidad_workers = 10;
    int cantidad_queries = 100;

    // Crear workers
    for (int i = 1; i <= cantidad_workers; i++) {
        crear_worker(i, 100 + i); // id, fd dummy
    }

    // Crear queries FIFO (todas con la misma prioridad)
    for (int i = 1; i <= cantidad_queries; i++) {
        // Prioridad fija para forzar FIFO puro
        crear_query("ruta/al/archivo", 1, 1000 + i); // path, prioridad, fd_query_control dummy
        log_info(master_logger, "Test FIFO: Query creada con ID esperado %d", i-1); // Suponiendo que el id_query_global arranca en 0
    }

    // Despertar al planificador por cada query
    for (int i = 0; i < cantidad_queries; i++) {
        sem_post(&sem_replanificar);
    }

    iniciar_planificador();
}