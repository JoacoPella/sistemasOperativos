#include "../include/main.h"

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "No se ingresaron todos los parametros del main\n");
        return EXIT_FAILURE;
    }

    archivo_config = strdup(argv[1]);
    worker_id = strdup(argv[2]);

    inicializar_worker();

    log_debug(worker_logger, "Iniciando Worker con archivo de configuracion: %s", archivo_config);
    log_debug(worker_logger, "Iniciando Worker con ID: %s", worker_id);

    iniciar_conexiones_iniciales(worker_id);

    while (1)
    {
        op_code codigo_operacion = recibir_operacion(fd_conexion_master);
        if (codigo_operacion <= 0)
        {
            log_error(worker_logger, "Error al recibir operación del Master o Master desconectado.");
            break;
        }

        switch (codigo_operacion)
        {
        case EJECUTAR_QUERY:
            log_info(worker_logger, "Master solicitó la ejecución de una Query.");
            manejar_ejecucion_query(fd_conexion_master);
            break;

        case DESALOJAR_QUERY:
            log_info(worker_logger, "Master solicitó el desalojo de una Query.");
            manejar_desalojo_query(fd_conexion_master);
            break;

        default:
            log_warning(worker_logger, "Operación desconocida recibida del Master: %d", codigo_operacion);
            break;
        }
    }

    terminar_programa();
    return 0;
}
