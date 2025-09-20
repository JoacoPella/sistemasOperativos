#include "../include/main.h"

void test_planificacion_simple();

int main(int argc, char* argv[]) {

    inicializar_master();

    test_planificacion_simple();

    terminar_programa();

    return 0;
}

void test_planificacion_simple() {
    // Crear un worker de prueba
    worker_t* worker = crear_worker(1, 100); // id=1, fd=100 (dummy)
    

    // Crear una query de prueba
    query_t* query = iniciarQuery("ruta/al/archivo", 2, 10); // path, prioridad, fd_query_control

    // Simular ciclo de planificación
    worker_t* worker_libre = buscar_worker_libre();
    query_t* query_ready = buscar_query_ready();

    if (worker_libre && query_ready) {
        // Asignar y ejecutar (usando la función delegada sugerida)
        asignar_worker_a_query(query_ready, worker_libre->id );
        cambiar_estado_query(query_ready, EXEC);
        cambiar_estado_worker(worker_libre, WORKER_OCUPADO);
        asignar_query_a_worker(worker_libre, query_ready->id);

        log_info(master_logger, "Test: Worker %d asignado a Query %d", worker_libre->id, query_ready->id);
    } else {
        log_info(master_logger, "Test: No se pudo asignar worker o query");
    }

}