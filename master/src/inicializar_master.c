#include "../include/inicializar_master.h"

void inicializar_master()
{
    inicializar_logs();
    inicializar_configs();
    lista_workers = list_create();
}

void inicializar_logs()
{
    master_logger = log_create("master_logger.log", "master_logger.log", true, log_level);
    if (master_logger == NULL)
    {
        log_error(master_logger, "Ocurrió un error con el master_logger");
        exit(EXIT_FAILURE);
    }
}

void inicializar_configs()
{
    master_config = config_create("master.config");

    if (master_config == NULL)
    {
        log_error(master_logger, "Ocurrio un error con las configs");
        exit(EXIT_FAILURE);
    }

    puerto_escucha = config_get_string_value(master_config, "PUERTO_ESCUCHA");
    algoritmo_planificacion = config_get_string_value(master_config, "ALGORITMO_PLANIFICACION");
    tiempo_again = config_get_int_value(master_config, "TIEMPO_AGING");
    log_level = parse_log_level(config_get_string_value(master_config, "LOG_LEVEL"));
}

void iniciar_servidor_master()
{
    fd_escucha = iniciar_servidor(puerto_escucha, master_logger, "MASTER INICIADO");
    if (fd_escucha == -1)
    {
        log_error(master_logger, "[MEMORIA] Error al iniciar servidor en puerto %s", puerto_escucha);
        exit(EXIT_FAILURE);
    }
    log_debug(master_logger, "[MEMORIA] Servidor escuchando en puerto %s", puerto_escucha);
}

void atender_conexiones_master()
{
    op_code respuestaOk = HANDSHAKE_OK;
    op_code respuestaError = HANDSHAKE_ERROR;

    while (1)
    {
        int fd_cliente = esperar_cliente(fd_escucha, master_logger, "Nueva conexión entrante");
        if (fd_cliente < 0)
            continue;

        op_code handshake = recibir_operacion(fd_cliente);

        // pthread_t hilo;
        int *arg = malloc(sizeof(int));
        *arg = fd_cliente;

        switch (handshake)
        {
        case HANDSHAKE_QUERY_CONTROL:
        {
            // Recibir los 3 parámetros: path, priority, query_id
            char *query_path = recibir_string(fd_cliente, master_logger);
            int priority = recibir_entero(fd_cliente, master_logger);
            char *query_id = recibir_string(fd_cliente, master_logger);

            if (query_path != NULL && priority != -1 && query_id != NULL)
            {
                log_info(master_logger, "Conexión de Query Control aceptada - ID: %s, Path: %s, Prioridad: %d (fd: %d)", query_id, query_path, priority, fd_cliente);
                enviar_operacion(fd_cliente, respuestaOk);

                // Para Checkpoint 1, solo handshake; en futuros, crear thread para manejar la query
                // pthread_create(&hilo, NULL, atender_query_control, arg);
                // pthread_detach(hilo);
            }
            else
            {
                log_error(master_logger, "Error recibiendo parámetros de Query Control (fd: %d)", fd_cliente);
                enviar_operacion(fd_cliente, respuestaError);
                close(fd_cliente);
                free(arg);
            }

            free(query_path);
            free(query_id);
        }
        break;

        case HANDSHAKE_WORKER:
        {
            char *worker_id = recibir_string(fd_cliente, master_logger);
            if (worker_id != NULL)
            {
                log_info(master_logger, "Conexión de Worker aceptada - ID: %s (fd: %d)", worker_id, fd_cliente);
                enviar_operacion(fd_cliente, respuestaOk);
                list_add(lista_workers, (void *)(intptr_t)fd_cliente);

                // Simulación de asignación a un Worker
                if (!list_is_empty(lista_workers))
                {
                    int fd_worker = (int)(intptr_t)list_get(lista_workers, 0); // Primer Worker
                    enviar_operacion(fd_worker, ASIGNAR_QUERY);
                    enviar_entero(fd_worker, master_logger, 1);            // Query ID
                    enviar_string(fd_worker, master_logger, "test.query"); // Path relativo
                    enviar_entero(fd_worker, master_logger, 0);            // PC inicial
                    log_info(master_logger, "Asignada Query 1 a Worker (fd: %d)", fd_worker);
                }

                pthread_t hilo;
                pthread_create(&hilo, NULL, atender_worker, arg);
                pthread_detach(hilo);
            }
            else
            {
                log_error(master_logger, "Error recibiendo ID de Worker (fd: %d)", fd_cliente);
                enviar_operacion(fd_cliente, respuestaError);
                close(fd_cliente);
                free(arg);
            }
            free(worker_id);
            break;
        }

        default:
            log_error(master_logger, "Handshake desconocido (%d), cerrando fd=%d", handshake, fd_cliente);
            enviar_operacion(fd_cliente, respuestaError);
            close(fd_cliente);
            free(arg);
            break;
        }
    }
}

void terminar_programa()
{
    config_destroy(master_config);
    log_destroy(master_logger);
    list_destroy(lista_workers);
    liberar_conexion(fd_escucha);
    liberar_conexion(fd_cliente_query_control);
    liberar_conexion(fd_cliente_worker);
}