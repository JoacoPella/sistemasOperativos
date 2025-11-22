#include "../include/main.h"

int main(int argc, char** argv) {

    inicializarQueryControl();
    
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <archivo_config> <archivo_query> <prioridad>\n", argv[0]);
        // queryControl.config concurrencia_A 1
        // queryControl.config concurrencia_B 2
        // queryControl.config setup_concurrencia 0
        // queryControl.config test 1
        // queryControl.config test2 2
        // queryControl.config test_deduplicacion 0
        exit(EXIT_FAILURE);
    }

    char* archivo_config = argv[1];
    char* archivo_query = argv[2];
    int prioridad = atoi(argv[3]);

    // Logeo lo que se manda
    log_debug(query_control_logger, "archivo_config: %s", archivo_config);
    log_debug(query_control_logger, "archivo_query: %s", archivo_query);
    log_debug(query_control_logger, "prioridad: %i", prioridad);

    iniciar_conexion_con_master(archivo_config, archivo_query, prioridad);

    // Crear hilo para atender al Master
    pthread_t hiloMaster;
    pthread_create(&hiloMaster, NULL, atender_master, (void*)&fd_conexion_master);
    pthread_join(hiloMaster,NULL);

    terminar_programa();

    return 0;
}
