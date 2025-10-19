#include "../include/atender_worker.h"

void* atender_worker_storage(void* arg) {
    int fd = *((int*)arg);
    free(arg);

    log_info(storage_logger, "Mock Storage: nueva conexión de Worker (fd=%d)", fd);

    int op;
    while (1) {
        op = recibir_operacion(fd);
        if (op == -1) {
            log_info(storage_logger, "Mock Storage: Worker desconectado (fd=%d)", fd);
            break;
        }

        switch (op) {
            case CREATE_FILE:
                // CREATE_FILE: según nota "NO ESPERA RECIBIR NADA"
                log_info(storage_logger, "Mock Storage: CREATE_FILE recibido (fd=%d). Respondiendo STORAGE_OK.", fd);
                enviar_operacion(fd, STORAGE_OK);
                break;

            case TRUNCATE_FILE: {
                // recibir: string file_tag, entero nuevo_tamanio
                char* file_tag = recibir_string(fd, storage_logger);
                int nuevo_tamanio = recibir_entero(fd, storage_logger);

                log_info(storage_logger, "Mock Storage: TRUNCATE_FILE %s -> size %d (fd=%d)", file_tag ? file_tag : "(null)", nuevo_tamanio, fd);

                // Simular OK
                enviar_operacion(fd, STORAGE_OK);

                if (file_tag) free(file_tag);
                break;
            }

            case WRITE_BLOCK_STORAGE: {
                // recibir: string file_tag, entero pagina_idx, buffer datos, tam_pagina
                char* file_tag = recibir_string(fd, storage_logger);
                int pagina_idx = recibir_entero(fd, storage_logger);

                // Para recibir buffer asumimos función recibir_buffer que devuelve puntero y setea tamaño
                int tam_pagina = 0;
                void* datos = recibir_buffer(fd, &tam_pagina, storage_logger);

                log_info(storage_logger, "Mock Storage: WRITE_BLOCK_STORAGE %s page %d size %d (fd=%d)",
                         file_tag ? file_tag : "(null)", pagina_idx, tam_pagina, fd);

                // Simular write exitoso -> STORAGE_OK
                enviar_operacion(fd, STORAGE_OK);

                if (datos) free(datos);
                if (file_tag) free(file_tag);
                break;
            }

            case TAG_FILE: {
                // recibir: origen_file_tag, destino_file_tag
                char* origen = recibir_string(fd, storage_logger);
                char* destino = recibir_string(fd, storage_logger);

                log_info(storage_logger, "Mock Storage: TAG_FILE de '%s' a '%s' (fd=%d)", origen ? origen : "(null)", destino ? destino : "(null)", fd);

                // Simular OK
                enviar_operacion(fd, STORAGE_OK);

                if (origen) free(origen);
                if (destino) free(destino);
                break;
            }

            case COMMIT_TAG: {
                // recibir: file_tag
                char* file_tag = recibir_string(fd, storage_logger);

                log_info(storage_logger, "Mock Storage: COMMIT_TAG %s (fd=%d)", file_tag ? file_tag : "(null)", fd);

                // Simular OK
                enviar_operacion(fd, STORAGE_OK);

                if (file_tag) free(file_tag);
                break;
            }

            case DELETE_TAG: {
                // recibir: file_tag
                char* file_tag = recibir_string(fd, storage_logger);

                log_info(storage_logger, "Mock Storage: DELETE_TAG %s (fd=%d)", file_tag ? file_tag : "(null)", fd);

                // Simular OK
                enviar_operacion(fd, STORAGE_OK);

                if (file_tag) free(file_tag);
                break;
            }

            default:
                log_warning(storage_logger, "Mock Storage: operación desconocida %d recibida (fd=%d)", op, fd);
                // Responder con error genérico si hace falta:
                enviar_operacion(fd, STORAGE_ERROR);
                break;
        }
    }

    close(fd);
    log_info(storage_logger, "Mock Storage: cerrada conexión Worker (fd=%d)", fd);
    pthread_exit(NULL);
}