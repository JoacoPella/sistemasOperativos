#include "../include/inicializar_storage.h"

void inicializar_storage()
{
    // 1. Leer la configuración principal del programa.
    inicializar_configs();
    // 2. Iniciar los logs para poder registrar todo.
    inicializar_logs();
    // 3. ¡LEER EL SUPERBLOQUE AHORA! Con esto cargamos los tamaños del FS.
    inicializar_superbloque(); 

    // 4. Con toda la configuración ya cargada, iniciamos el servidor.
    iniciar_servidor_storage();
    // 5. Y finalmente, nos ponemos a atender las conexiones.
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

void inicializar_superbloque() {
    char* ruta_superbloque = string_from_format("%s/superblock.config", punto_montaje);
    t_config* superblock_config = config_create(ruta_superbloque);
    
    if (superblock_config == NULL) {
        log_error(storage_logger, "Error al leer superblock.config");
        exit(EXIT_FAILURE);
    }

    fs_size = config_get_int_value(superblock_config, "FS_SIZE");
    block_size = config_get_int_value(superblock_config, "BLOCK_SIZE");
    
    log_info(storage_logger, "Superbloque inicializado - FS_SIZE: %d, BLOCK_SIZE: %d", fs_size, block_size);
    
    config_destroy(superblock_config);
    free(ruta_superbloque);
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
                    log_warning(storage_logger, "valor de fs_size: %i", fs_size);
                    enviar_entero(cliente, storage_logger, fs_size);
                    log_warning(storage_logger, "valor de block_size: %i", block_size);
                    enviar_entero(cliente, storage_logger, block_size);
                    
                    // crear hilo para atender al worker
                    pthread_t hilo_worker;
                    pthread_create(&hilo_worker, NULL, (void*)atender_worker_storage, (void*)&cliente);
                    pthread_join(hilo_worker, NULL); // Detach para que los recursos se liberen automáticamente
                    /* no seria pthread_detach(hilo_worker); */
                    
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