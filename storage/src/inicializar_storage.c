#include "../include/inicializar_storage.h"

void inicializar_storage()
{
    inicializar_configs();
    inicializar_logs();
    inicializar_superbloque();
    iniciar_servidor_storage();
    atender_conexiones_storage();

}

void inicializar_logs()
{
    storage_logger = log_create("storage_logger.log", "storage_logger.log", true, log_level);
    if (storage_logger == NULL)
    {
        log_error(storage_logger, "Ocurrió un error con el storage_logger");
        exit(EXIT_FAILURE);
    }
}

void inicializar_configs()
{
    storage_config = config_create("storage.config");

    if (storage_config == NULL)
    {
        log_error(storage_logger, "Ocurrio un error con las configs");
        exit(EXIT_FAILURE);
    }

    puerto_storage = config_get_string_value(storage_config, "PUERTO_ESCUCHA");
    fresh_start = config_get_string_value(storage_config, "FRESH_START");
    punto_montaje = config_get_string_value(storage_config, "PUNTO_MONTAJE");
    retardo_operacion = config_get_int_value(storage_config, "RETARDO_OPERACION");
    retardo_acceso_bloque = config_get_int_value(storage_config, "RETARDO_ACCESO_BLOQUE");
    log_level = parse_log_level(config_get_string_value(storage_config, "LOG_LEVEL"));
}

void iniciar_servidor_storage()
{
    log_info(storage_logger, "Iniciando servidor Storage");
    socket_servidor = iniciar_servidor(puerto_storage, storage_logger, "Storage iniciado");
    if (socket_servidor == -1)
    {
        log_error(storage_logger, "Error iniciando servidor Storage");
        exit(EXIT_FAILURE);
    }
    log_debug(storage_logger, "Storage escuchando en puerto %s", puerto_storage);
}

void atender_conexiones_storage()
{
    while (1)
    {
        int cliente = esperar_cliente(socket_servidor, storage_logger, "Nueva conexión de Worker");
        if (cliente != -1)
        {
            op_code code_op = recibir_operacion(cliente);
            if (code_op == HANDSHAKE_STORAGE)
            {
                char *worker_id = recibir_string(cliente, storage_logger);
                if (worker_id != NULL)
                {
                    log_info(storage_logger, "Conexión de Worker aceptada - ID: %s (fd: %d)", worker_id, cliente);
                    enviar_operacion(cliente, HANDSHAKE_OK);
                    free(worker_id);
                }
                else
                {
                    log_error(storage_logger, "Error recibiendo ID de Worker");
                    enviar_operacion(cliente, HANDSHAKE_ERROR);
                }
            }
            else
            {
                log_error(storage_logger, "Handshake inválido de cliente (fd: %d)", cliente);
                enviar_operacion(cliente, HANDSHAKE_ERROR);
            }
            close(cliente); 
        }
    }
}

void terminar_programa()
{
    config_destroy(storage_config);
    log_destroy(storage_logger);
    close(socket_servidor);
}