#include "../include/main.h" 

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "No se ingresaron todos los parametros del main\n");
        return EXIT_FAILURE;
    }

    char *archivo_config = strdup(argv[1]); 
    char *worker_id = strdup(argv[2]);

    inicializar_worker(archivo_config); 

    log_debug(worker_logger, "Iniciando Worker con archivo de configuracion: %s", archivo_config);
    log_debug(worker_logger, "Iniciando Worker con ID: %s", worker_id);

    iniciar_conexiones_iniciales(worker_id); 

    // Loop principal: Integra lógica de esperar_instrucciones_master() aquí
    while (1)
    {
        op_code codigo_operacion = recibir_operacion(fd_conexion_master);
        if (codigo_operacion <= 0)
        {
            log_error(worker_logger, "Error al recibir operación del Master o Master desconectado.");
            terminar_programa();
            free(archivo_config);
            free(worker_id);
            return EXIT_FAILURE;
        }

        switch (codigo_operacion)
        {
        case ASIGNAR_QUERY:
            log_info(worker_logger, "Master solicitó la ejecución de una Query.");
            // Recibir datos de Query (integrado de esperar_instrucciones_master)
            int query_id = recibir_entero(fd_conexion_master, worker_logger);
            char *relative_path = recibir_string(fd_conexion_master, worker_logger);
            int pc_inicial = recibir_entero(fd_conexion_master, worker_logger);

            // Construir path completo
            char *full_path = string_new();
            string_append_with_format(&full_path, "%s/%s", path_query, relative_path);
            log_info(worker_logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_id, full_path);

            // Inicializar contexto (integrado)
            contexto = malloc(sizeof(t_query_context));
            if (contexto == NULL)
            {
                log_error(worker_logger, "Error alloc contexto para Query %d", query_id);
                free(full_path);
                free(relative_path);
                break;
            }
            contexto->query_id = query_id;
            contexto->pc = pc_inicial;
            contexto->interrupcion = false;
            contexto->instrucciones = cargar_instrucciones(full_path); 

            if (contexto->instrucciones == NULL || list_is_empty(contexto->instrucciones))
            {
                log_error(worker_logger, "Error cargando instrucciones para Query %d", query_id);
                notificar_master_fin_query(query_id, true); 
                liberar_contexto();                         
                free(full_path);
                free(relative_path);
                break;
            }

            // Ejecutar ciclo
            run_query_cycle(); 

            // Liberar
            liberar_contexto();
            free(full_path);
            free(relative_path);
            break;

        case DESALOJAR_QUERY:
            log_info(worker_logger, "Master solicitó el desalojo de una Query.");
            manejar_desalojo_query(fd_conexion_master); // De controlador_query_control.c, actualizado abajo
            break;

        default:
            log_warning(worker_logger, "Operación desconocida recibida del Master: %d", codigo_operacion);
            break;
        }
    }

    free(archivo_config);
    free(worker_id);
    terminar_programa();
    return 0;
}
