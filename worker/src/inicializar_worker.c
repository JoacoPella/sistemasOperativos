#include "../include/inicializar_worker.h"

void inicializar_worker()
{
    inicializar_logs();
    inicializar_configs();
}

void inicializar_logs()
{
    worker_logger = log_create("worker_logger.log", "WORKER", true, log_level);
    if (worker_logger == NULL)
    {
        fprintf(stderr, "Error creando logger\n");
        exit(EXIT_FAILURE);
    }
}

void inicializar_configs()
{
    worker_config = config_create(archivo_config);
    if (worker_config == NULL)
    {
        log_error(worker_logger, "Error leyendo configuración");
        exit(EXIT_FAILURE);
    }

    ip_master = strdup(config_get_string_value(worker_config, "IP_MASTER"));
    puerto_master = strdup(config_get_string_value(worker_config, "PUERTO_MASTER"));
    ip_storage = strdup(config_get_string_value(worker_config, "IP_STORAGE"));
    puerto_storage = strdup(config_get_string_value(worker_config, "PUERTO_STORAGE"));
    tam_memoria = config_get_int_value(worker_config, "TAM_MEMORIA");
    retardo_memoria = config_get_int_value(worker_config, "RETARDO_MEMORIA");
    algoritmo_reemplazo = strdup(config_get_string_value(worker_config, "ALGORITMO_REEMPLAZO"));
    path_query = strdup(config_get_string_value(worker_config, "PATH_QUERIES"));
    log_level = parse_log_level(config_get_string_value(worker_config, "LOG_LEVEL"));
}

void conectar_a_master(char *ip, char *puerto, int *fd_destino)
{
    log_info(worker_logger, "Conectando Worker con Master (Puerto: %s)", puerto);
    *fd_destino = crear_conexion(ip, puerto);
    if (*fd_destino == -1)
    {
        log_error(worker_logger, "Error conectando con Master");
        exit(EXIT_FAILURE);
    }
    log_info(worker_logger, "Conexión con Master establecida (fd: %d)", *fd_destino);
}

void conectar_a_storage(char *ip, char *puerto, int *fd_destino)
{
    log_info(worker_logger, "Conectando Worker con Storage (Puerto: %s)", puerto);
    *fd_destino = crear_conexion(ip, puerto);
    if (*fd_destino == -1)
    {
        log_error(worker_logger, "Error conectando con Storage");
        exit(EXIT_FAILURE);
    }
    log_info(worker_logger, "Conexión con Storage establecida (fd: %d)", *fd_destino);
}

void enviar_handshake_worker_master(int socket_fd, char *worker_id)
{
    op_code handshake = HANDSHAKE_WORKER;
    log_debug(worker_logger, "Iniciando handshake con Master (ID: %s)", worker_id);
    enviar_operacion(socket_fd, handshake);
    enviar_string(socket_fd, worker_logger, worker_id);
}

void enviar_handshake_worker_storage(int socket_fd, char *worker_id)
{
    op_code handshake = HANDSHAKE_STORAGE;
    log_debug(worker_logger, "Iniciando handshake con Storage (ID: %s)", worker_id);
    enviar_operacion(socket_fd, handshake);
    enviar_string(socket_fd, worker_logger, worker_id);
}

void recibir_handshake(int socket_fd, char *modulo)
{
    op_code result = recibir_operacion(socket_fd);
    if (result == HANDSHAKE_OK)
    {
        log_info(worker_logger, "Handshake con %s completado", modulo);
    }
    else
    {
        log_error(worker_logger, "Handshake rechazado por %s", modulo);
        close(socket_fd);
        exit(EXIT_FAILURE);
    }
}

void iniciar_conexiones_iniciales(char *worker_id)
{
    conectar_a_storage(ip_storage, puerto_storage, &fd_conexion_storage);
    enviar_handshake_worker_storage(fd_conexion_storage, worker_id);
    recibir_handshake(fd_conexion_storage, "Storage");

    conectar_a_master(ip_master, puerto_master, &fd_conexion_master);
    enviar_handshake_worker_master(fd_conexion_master, worker_id);
    recibir_handshake(fd_conexion_master, "Master");
}

void inicializar_contexto(int query_id, int initial_pc, const char *full_path)
{
    if (contexto)
    {
        if (contexto->instrucciones)
        {
            for (int i = 0; i < list_size(contexto->instrucciones); i++)
                free(list_get(contexto->instrucciones, i));
            list_destroy(contexto->instrucciones);
        }
        free(contexto);
    }
    contexto = malloc(sizeof(contexto));
    contexto->query_id = query_id;
    contexto->pc = initial_pc;
    contexto->interrupcion = false;
    contexto->instrucciones = cargar_instrucciones(full_path);
    if (contexto->instrucciones == NULL || list_is_empty(contexto->instrucciones))
    {
        log_error(worker_logger, "Error cargando instrucciones para Query %d", query_id);
    }
    else
    {
        log_info(worker_logger, "Contexto creado para Query %d con PC: %d", query_id, initial_pc);
    }
}

void esperar_instrucciones_master()
{
    while (1)
    {
        op_code operacion = recibir_operacion(fd_conexion_master);
        if (operacion <= 0)
        {
            log_error(worker_logger, "Desconexión o error con Master (Worker %s)", worker_id);
            break;
        }
        if (operacion == ASIGNAR_QUERY)
        {
            int current_query_id = recibir_entero(fd_conexion_master, worker_logger);
            char *relative_path = recibir_string(fd_conexion_master, worker_logger);
            int pc = recibir_entero(fd_conexion_master, worker_logger);

            char *full_path = string_new();
            string_append_with_format(&full_path, "%s/%s", path_query, relative_path);
            log_info(worker_logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", current_query_id, full_path);

            inicializar_contexto(current_query_id, pc, full_path);

            if (contexto == NULL || contexto->instrucciones == NULL || list_is_empty(contexto->instrucciones))
            {
                log_error(worker_logger, "No se pudo inicializar contexto para Query %d", current_query_id);
                free(full_path);
                free(relative_path);
                continue;
            }

            run_query_cycle();

            // Liberar instrucciones y contexto después del ciclo
            for (int i = 0; i < list_size(contexto->instrucciones); i++)
            {
                free(list_get(contexto->instrucciones, i));
            }
            list_destroy(contexto->instrucciones);
            free(contexto);
            contexto = NULL;

            free(full_path);
            free(relative_path);
        }
        else
        {
            log_warning(worker_logger, "Operación desconocida de Master: %d", operacion);
        }
    }
}

void terminar_programa()
{
    config_destroy(worker_config);
    log_destroy(worker_logger);
    liberar_conexion(fd_conexion_master);
    liberar_conexion(fd_conexion_storage);
    if (contexto)
    {
        if (contexto->instrucciones)
        {
            for (int i = 0; i < list_size(contexto->instrucciones); i++)
                free(list_get(contexto->instrucciones, i));
            list_destroy(contexto->instrucciones);
        }
        free(contexto);
    }
}
