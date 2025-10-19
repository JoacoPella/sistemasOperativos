#include "../include/instrucciones_worker.h"
#include "../include/main.h" 
#include "../include/memoria_interna.h" 

static void parse_file_tag(const char* file_tag_str, char** file, char** tag) {
    char* copia = strdup(file_tag_str);
    *file = strdup(strtok(copia, ":"));
    *tag = strdup(strtok(NULL, ":"));
    free(copia);
}

// Función auxiliar para enviar una solicitud simple a Storage y manejar la respuesta.
static bool enviar_solicitud_storage_simple(op_code operacion, const char* file_tag) {
    enviar_operacion(fd_conexion_storage, operacion);
    enviar_string(fd_conexion_storage, worker_logger, (char*)file_tag);

    op_code respuesta = recibir_operacion(fd_conexion_storage);
    if (respuesta == STORAGE_OK) {
        return true;
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para la operación en %s.", contexto->query_id, file_tag);
        notificar_master_fin_query(contexto->query_id, true);
        return false;
    }
}

// =================================================================
// =================== INSTRUCCIONES SIMPLES =======================
// =================================================================

void execute_create(char **params, int param_count) {
    if (param_count != 1) {
        log_error(worker_logger, "CREATE: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];

    if (enviar_solicitud_storage_simple(CREATE_FILE, file_tag)) {
        log_info(worker_logger, "## Query %d: Instrucción CREATE (%s) realizada.", contexto->query_id, file_tag);
        char *file, *tag;
        parse_file_tag(file_tag, &file, &tag);
        crear_tabla_paginas(file, tag, 0); // Archivo nuevo tiene 0 páginas
        free(file); free(tag);
    }
    aplicar_retardo_memoria();
}

void execute_truncate(char **params, int param_count) {
    if (param_count != 2) {
        log_error(worker_logger, "TRUNCATE: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];
    int nuevo_tamanio = atoi(params[1]);

    enviar_operacion(fd_conexion_storage, TRUNCATE_FILE);
    enviar_string(fd_conexion_storage, worker_logger, file_tag);
    enviar_entero(fd_conexion_storage, worker_logger, nuevo_tamanio);

    op_code respuesta = recibir_operacion(fd_conexion_storage);
    if (respuesta == STORAGE_OK) {
        log_info(worker_logger, "## Query %d: Instrucción TRUNCATE (%s a %d bytes) realizada.", contexto->query_id, file_tag, nuevo_tamanio);        
        // Si la tabla ya existe, la liberamos para crear la nueva con el tamaño correcto.
        liberar_tabla_paginas_file_tag(file_tag);
        
        char *file, *tag;
        parse_file_tag(file_tag, &file, &tag);
        // Creamos la nueva tabla de páginas con la cantidad de páginas actualizada.
        int cant_paginas = (nuevo_tamanio + tam_pagina - 1) / tam_pagina;
        crear_tabla_paginas(file, tag, cant_paginas);
        free(file); free(tag);
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para TRUNCATE (%s).", contexto->query_id, file_tag);
        notificar_master_fin_query(contexto->query_id, true);
    }
    aplicar_retardo_memoria();
}

void execute_delete(char **params, int param_count) {
    if (param_count != 1) {
        log_error(worker_logger, "DELETE: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];

    if (enviar_solicitud_storage_simple(DELETE_TAG, file_tag)) {
        log_info(worker_logger, "## Query %d: Instrucción DELETE (%s) realizada.", contexto->query_id, file_tag);
        liberar_tabla_paginas_file_tag(file_tag);
    }
    aplicar_retardo_memoria();
}


// =================================================================
// =============== INSTRUCCIONES (MEMORIA) ===============
// =================================================================

// Traduce una dirección lógica a una dirección física
static void* traducir_direccion_logica(const char* file_tag, t_tabla_de_paginas* tabla, int direccion_logica) {
    int nro_pagina = direccion_logica / tam_pagina;
    int offset_en_pagina = direccion_logica % tam_pagina;

    if (nro_pagina >= tabla->cant_paginas) {
        log_error(worker_logger, "Acceso a memoria: Segmentation Fault. Dirección lógica %d fuera de los límites del archivo.", direccion_logica);
        return NULL;
    }

    if (!tabla->paginas[nro_pagina].bit_presencia) {
        if (manejar_page_fault(file_tag, nro_pagina, tabla) == -1) {
            log_error(worker_logger, "Acceso a memoria: No se pudo manejar el page fault. Abortando.");
            return NULL;
        }
    }

    int nro_marco = tabla->paginas[nro_pagina].nro_marco;
    return espacio_memoria_principal + (nro_marco * tam_pagina) + offset_en_pagina;
}


static bool gestionar_acceso_paginado(const char* file_tag, int direccion_logica, void* data_buffer, int tamanio, bool es_escritura) {
    char *file, *tag;
    parse_file_tag(file_tag, &file, &tag);
    t_tabla_de_paginas* tabla = obtener_tabla_paginas(file, tag);
    free(file); free(tag);

    if (tabla == NULL) {
        log_error(worker_logger, "Acceso a memoria: No se encontró la tabla de páginas para %s", file_tag);
        return false;
    }

    int bytes_transferidos = 0;
    int dirlogica_actual = direccion_logica;

    while (bytes_transferidos < tamanio) {
        void* direccion_fisica = traducir_direccion_logica(file_tag, tabla, dirlogica_actual);
        if (direccion_fisica == NULL) {
            return false;
        }

        // Calcular cuántos bytes se pueden operar en esta página sin cruzar el limite
        int offset_en_pagina = dirlogica_actual % tam_pagina;
        int bytes_en_pagina = tam_pagina - offset_en_pagina;
        int bytes_restantes = tamanio - bytes_transferidos;
        int bytes_a_copiar = (bytes_en_pagina < bytes_restantes) ? bytes_en_pagina : bytes_restantes;

        if (es_escritura) {
            memcpy(direccion_fisica, data_buffer + bytes_transferidos, bytes_a_copiar);
        } else {
            memcpy(data_buffer + bytes_transferidos, direccion_fisica, bytes_a_copiar);
        }
        aplicar_retardo_memoria();

        // Log obligatorio
        const char* accion = es_escritura ? "ESCRIBIR" : "LEER";
        log_info(worker_logger, "Query %d: Acción: %s - Dirección Física: %ld - Valor: %.*s", contexto->query_id, accion, (long)(direccion_fisica - espacio_memoria_principal), bytes_a_copiar, (char*)direccion_fisica);

        // Actualizar metadatos
        int nro_pagina = dirlogica_actual / tam_pagina;
        if (es_escritura) {
            tabla->paginas[nro_pagina].bit_modificado = true;
        }
        tabla->paginas[nro_pagina].bit_uso = true;
        tabla->paginas[nro_pagina].timestamp_ultimo_uso = time(NULL);

        bytes_transferidos += bytes_a_copiar;
        dirlogica_actual += bytes_a_copiar;
    }
    return true;
}

void execute_write(char **params, int param_count) {
    if (param_count != 3) {
        log_error(worker_logger, "WRITE: Parámetros incorrectos. Se esperaban 3.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];
    int direccion_logica = atoi(params[1]);
    char* contenido = params[2];
    int bytes_a_escribir = strlen(contenido);

    if (!gestionar_acceso_paginado(file_tag, direccion_logica, contenido, bytes_a_escribir, true)) {
        notificar_master_fin_query(contexto->query_id, true);
    }
}

void execute_read(char **params, int param_count) {
    if (param_count != 2) {
        log_error(worker_logger, "READ: Parámetros incorrectos. Se esperaban 2.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];
    int tamanio_a_leer = atoi(params[1]);
    int direccion_logica = 0; // READ siempre lee desde el inicio

    char* buffer_lectura = malloc(tamanio_a_leer + 1);
    
    if (gestionar_acceso_paginado(file_tag, direccion_logica, buffer_lectura, tamanio_a_leer, false)) {
        buffer_lectura[tamanio_a_leer] = '\0';
        enviar_operacion(fd_conexion_master, QUERY_READ_OK);
        enviar_entero(fd_conexion_master, worker_logger, contexto->query_id);
        enviar_string(fd_conexion_master, worker_logger, file_tag);
        enviar_string(fd_conexion_master, worker_logger, buffer_lectura);
    } else {
        notificar_master_fin_query(contexto->query_id, true);
    }
    free(buffer_lectura);
}

// =================================================================
// =============== INSTRUCCIONES DE PERSISTENCIA ===================
// =================================================================

void execute_flush(char **params, int param_count) {
    if (param_count != 1) { 
        log_error(worker_logger, "FLUSH: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return; 
    }
    char* file_tag = params[0];
    
    char *file, *tag;
    parse_file_tag(file_tag, &file, &tag);
    t_tabla_de_paginas* tabla = obtener_tabla_paginas(file, tag);
    free(file); free(tag);

    if (tabla == NULL) { 
        log_error(worker_logger, "FLUSH: No se encontró la tabla de páginas para %s", file_tag);
        notificar_master_fin_query(contexto->query_id, true);
        return; 
    }
    
    log_info(worker_logger, "## Query %d: Iniciando FLUSH para %s.", contexto->query_id, file_tag);

    for (int i = 0; i < tabla->cant_paginas; i++) {
        if (tabla->paginas[i].bit_presencia && tabla->paginas[i].bit_modificado) {
            int nro_marco = tabla->paginas[i].nro_marco;
            void* direccion_fisica = espacio_memoria_principal + (nro_marco * tam_pagina);

            enviar_operacion(fd_conexion_storage, WRITE_BLOCK_STORAGE);
            enviar_string(fd_conexion_storage, worker_logger, file_tag);
            enviar_entero(fd_conexion_storage, worker_logger, i);
            enviar_buffer(fd_conexion_storage, worker_logger, direccion_fisica, tam_pagina);

            if (recibir_operacion(fd_conexion_storage) == STORAGE_OK) {
                tabla->paginas[i].bit_modificado = false;
                log_debug(worker_logger, "Página %d de %s flusheada a Storage.", i, file_tag);
            } else {
                log_error(worker_logger, "FLUSH: Storage devolvió error al escribir la página %d de %s.", i, file_tag);
                // Decisión de diseño: ¿continuar o abortar? Por ahora, continuamos.
            }
        }
    }
    aplicar_retardo_memoria();
}

void execute_commit(char **params, int param_count) {
    if (param_count != 1) { 
        log_error(worker_logger, "COMMIT: Parámetros incorrectos.");
        return; 
    }
    char* file_tag = params[0];

    log_info(worker_logger, "COMMIT: Ejecutando FLUSH implícito para %s.", file_tag);
    execute_flush(params, param_count);
    
    enviar_operacion(fd_conexion_storage, COMMIT_TAG);
    enviar_string(fd_conexion_storage, worker_logger, file_tag);

    if (recibir_operacion(fd_conexion_storage) == STORAGE_OK) {
        // El log de "Instrucción realizada" ya se hace en el ciclo principal.
    } else {
        log_error(worker_logger, "COMMIT: Storage devolvió error para %s.", file_tag);
        notificar_master_fin_query(contexto->query_id, true);
    }
    aplicar_retardo_memoria();
}

// Añade esta función en instrucciones_worker.c

void execute_tag(char **params, int param_count)
{
    if (param_count != 2) {
        log_error(worker_logger, "TAG: Cantidad de parámetros incorrecta. Se esperaban 2 (origen y destino).");
        notificar_master_fin_query(contexto->query_id, true); // Notificar error
        return;
    }

    char* origen_file_tag = params[0];
    char* destino_file_tag = params[1];

    // 1. Enviar solicitud a Storage
    enviar_operacion(fd_conexion_storage, TAG_FILE);
    enviar_string(fd_conexion_storage, worker_logger, origen_file_tag);
    enviar_string(fd_conexion_storage, worker_logger, destino_file_tag);

    // 2. Esperar respuesta de Storage
    op_code respuesta = recibir_operacion(fd_conexion_storage);

    if (respuesta == STORAGE_OK) {
        // Nota: No es necesario crear una tabla de páginas aquí. Se creará si se
        // realiza un TRUNCATE, o sus páginas se cargarán bajo demanda con READ/WRITE.
    } else {
        log_error(worker_logger, "TAG: Storage devolvió error para de '%s' a '%s'.", origen_file_tag, destino_file_tag);
        notificar_master_fin_query(contexto->query_id, true);
    }
    
    aplicar_retardo_memoria();
}

void execute_end_op(char **params, int param_count){}