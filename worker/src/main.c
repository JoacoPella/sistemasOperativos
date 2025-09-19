#include "../include/main.h"

int main(int argc, char **argv)
{
    inicializar_worker();

    if (argc < 3)
    {
        log_error(worker_logger, "No se ingresaron todos los parametros del main");
        terminar_programa();
        return EXIT_FAILURE;
    }

    char* archivo_config = strdup(argv[1]);
    char* worker_id = strdup(argv[2]);

    log_debug(worker_logger, "Iniciando Worker con archivo de configuracion: %s", archivo_config);
    log_debug(worker_logger, "Iniciando Worker con ID: %s", worker_id);

    iniciar_conexiones_iniciales(worker_id);
    esperar_instrucciones_master();

    terminar_programa();

    return 0;
}
