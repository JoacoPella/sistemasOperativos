#include "../include/main.h"

int main(int argc, char* argv[]) {

    inicializar_master();

    // testear la creacion de query
    query_t* nueva_query = iniciarQuery("ruta/al/archivo", 5, 1);
    if (nueva_query) {
        log_info(master_logger, "Query creada - ID: %d, Path: %s, Prioridad: %d", nueva_query->id, nueva_query->path, nueva_query->prioridad);
        destruirQuery(nueva_query);
    }

    terminar_programa();

    return 0;
}
