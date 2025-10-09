#include "../include/instrucciones_worker.h"
#include "../include/memoria_interna.h" // Para usar las funciones de memoria

// Función auxiliar para no repetir código. Parsea "FILE:TAG" en dos strings.
// Recuerda hacer free() de file y tag después de usarlos.
static void parse_file_tag(const char* file_tag_str, char** file, char** tag) {
    char* copia = strdup(file_tag_str);
    *file = strdup(strtok(copia, ":"));
    *tag = strdup(strtok(NULL, ":"));
    free(copia);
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

    enviar_operacion(fd_conexion_storage, CREATE_FILE);
    enviar_string(fd_conexion_storage, worker_logger, file_tag);

    op_code respuesta = recibir_operacion(fd_conexion_storage);
    if (respuesta == STORAGE_OK) {
        log_info(worker_logger, "## Query %d: Instrucción CREATE (%s) realizada.", contexto->query_id, file_tag);
        char *file, *tag;
        parse_file_tag(file_tag, &file, &tag);
        crear_tabla_paginas(file, tag, 0); // Archivo nuevo tiene 0 páginas
        free(file); free(tag);
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para CREATE (%s).", contexto->query_id, file_tag);
        notificar_master_fin_query(contexto->query_id, true);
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
        liberar_tabla_paginas_file_tag(file_tag);
        char *file, *tag;
        parse_file_tag(file_tag, &file, &tag);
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

    enviar_operacion(fd_conexion_storage, DELETE_TAG);
    enviar_string(fd_conexion_storage, worker_logger, file_tag);

    op_code respuesta = recibir_operacion(fd_conexion_storage);
    if (respuesta == STORAGE_OK) {
        log_info(worker_logger, "## Query %d: Instrucción DELETE (%s) realizada.", contexto->query_id, file_tag);
        liberar_tabla_paginas_file_tag(file_tag);
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para DELETE (%s).", contexto->query_id, file_tag);
        notificar_master_fin_query(contexto->query_id, true);
    }
    aplicar_retardo_memoria();
}


// =================================================================
// =============== INSTRUCCIONES COMPLEJAS (MEMORIA) ===============
// =================================================================

void execute_write(char **params, int param_count) {
    if (param_count != 3) {
        log_error(worker_logger, "WRITE: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];
    int direccion_logica = atoi(params[1]);
    void* contenido = params[2];
    int tamanio_contenido = strlen(contenido);

    //
    // --- AQUÍ VA LA LÓGICA COMPLEJA DE MANEJO DE MEMORIA VIRTUAL ---
    //
    // 1. CALCULAR PÁGINAS Y OFFSETS:
    //    - int pagina_inicial = direccion_logica / tam_pagina;
    //    - int offset_inicial = direccion_logica % tam_pagina;
    //    - int bytes_a_escribir = tamanio_contenido;
    //    - int bytes_escritos = 0;
    //
    // 2. OBTENER TABLA DE PÁGINAS:
    //    - t_tabla_de_paginas* tabla = obtener_tabla_paginas(...);
    //
    // 3. BUCLE DE ESCRITURA (mientras bytes_escritos < bytes_a_escribir):
    //    - CALCULAR PÁGINA Y OFFSET ACTUAL
    //    - VERIFICAR PRESENCIA:
    //      - if (!tabla->paginas[pagina_actual].bit_presencia) {
    //          // ¡PAGE FAULT!
    //          // a. buscar_marco_libre() o ejecutar algoritmo de reemplazo para obtener un nro_marco.
    //          // b. Si hubo víctima y estaba modificada (dirty), enviarla a Storage (lógica de FLUSH para una página).
    //          // c. Pedir a Storage la página que necesitamos:
    //          //    enviar_operacion(fd_conexion_storage, READ_BLOCK_STORAGE);
    //          //    enviar_string(fd_conexion_storage, ..., file_tag);
    //          //    enviar_entero(fd_conexion_storage, ..., pagina_actual);
    //          //    void* datos_pagina = recibir_buffer(fd_conexion_storage, ..., tam_pagina);
    //          // d. Copiar datos_pagina a la memoria principal en la posición del marco.
    //          //    memcpy(espacio_memoria_principal + (nro_marco * tam_pagina), datos_pagina, tam_pagina);
    //          // e. Actualizar la tabla de páginas: bit_presencia=true, nro_marco=...
    //      - }
    //
    //    - OBTENER DIRECCIÓN FÍSICA:
    //      - int nro_marco = tabla->paginas[pagina_actual].nro_marco;
    //      - void* direccion_fisica = espacio_memoria_principal + (nro_marco * tam_pagina) + offset_en_pagina;
    //
    //    - ESCRIBIR EN MEMORIA:
    //      - Calcular cuántos bytes escribir en esta página sin pasarse.
    //      - memcpy(direccion_fisica, contenido + bytes_escritos, bytes_a_copiar);
    //
    //    - ACTUALIZAR METADATOS:
    //      - tabla->paginas[pagina_actual].bit_modificado = true;
    //      - tabla->paginas[pagina_actual].bit_uso = true;
    //      - aplicar_retardo_memoria();
    //
    //    - AVANZAR AL SIGUIENTE CICLO:
    //      - Actualizar bytes_escritos, pagina_actual, etc.
    //
    log_info(worker_logger, "## Query %d: Instrucción WRITE (%s en %d) realizada.", contexto->query_id, file_tag, direccion_logica);
}

void execute_read(char **params, int param_count) {
    if (param_count != 3) {
        log_error(worker_logger, "READ: Parámetros incorrectos.");
        notificar_master_fin_query(contexto->query_id, true);
        return;
    }
    char* file_tag = params[0];
    int direccion_logica = atoi(params[1]);
    int tamanio_a_leer = atoi(params[2]);

    //
    // --- LÓGICA DE LECTURA MUY SIMILAR A WRITE ---
    //
    // 1. PREPARAR BUFFER DE LECTURA:
    //    - char* buffer_lectura = malloc(tamanio_a_leer + 1);
    //
    // 2. BUCLE DE LECTURA (mientras bytes_leidos < tamanio_a_leer):
    //    - La lógica de PAGE FAULT es IDÉNTICA a la de WRITE. Si la página no
    //      está, hay que traerla de Storage.
    //
    //    - OBTENER DIRECCIÓN FÍSICA
    //
    //    - LEER DE MEMORIA:
    //      - memcpy(buffer_lectura + bytes_leidos, direccion_fisica, bytes_a_copiar);
    //
    //    - ACTUALIZAR METADATOS:
    //      - tabla->paginas[pagina_actual].bit_uso = true;
    //      - aplicar_retardo_memoria();
    //
    
    char* buffer_leido = "CONTENIDO_SIMULADO"; // Reemplazar con el buffer real
    
    // Enviar al Master el contenido leído
    enviar_operacion(fd_conexion_master, QUERY_LECTURA_OK); // Necesitarás este op_code
    enviar_entero(fd_conexion_master, worker_logger, contexto->query_id);
    enviar_string(fd_conexion_master, worker_logger, buffer_leido);

    log_info(worker_logger, "## Query %d: Instrucción READ (%s en %d, %d bytes) realizada. Contenido: '%s'", contexto->query_id, file_tag, direccion_logica, tamanio_a_leer, buffer_leido);
    // free(buffer_lectura);
}

// =================================================================
// =============== INSTRUCCIONES DE PERSISTENCIA ===================
// =================================================================

void execute_flush(char **params, int param_count) {
    if (param_count != 1) { /*...*/ return; }
    char* file_tag = params[0];
    
    char *file, *tag;
    parse_file_tag(file_tag, &file, &tag);
    t_tabla_de_paginas* tabla = obtener_tabla_paginas(file, tag);
    free(file); free(tag);

    if (tabla == NULL) { /*...*/ return; }
    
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
                log_info(worker_logger, "Página %d de %s flusheada a Storage.", i, file_tag);
            }
        }
    }
    log_info(worker_logger, "## Query %d: Instrucción FLUSH para %s realizada.", contexto->query_id, file_tag);
    aplicar_retardo_memoria();
}

void execute_commit(char **params, int param_count) {
    if (param_count != 1) { /*...*/ return; }
    char* file_tag = params[0];

    log_info(worker_logger, "COMMIT: Ejecutando FLUSH implícito para %s.", file_tag);
    execute_flush(params, param_count);
    
    enviar_operacion(fd_conexion_storage, COMMIT_TAG);
    enviar_string(fd_conexion_storage, worker_logger, file_tag);

    if (recibir_operacion(fd_conexion_storage) == STORAGE_OK) {
        log_info(worker_logger, "## Query %d: Instrucción COMMIT (%s) realizada.", contexto->query_id, file_tag);
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para COMMIT (%s).", contexto->query_id, file_tag);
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
        log_info(worker_logger, "## Query %d: Instrucción TAG de '%s' a '%s' realizada con éxito.", contexto->query_id, origen_file_tag, destino_file_tag);
        // Nota: No es necesario crear una tabla de páginas aquí. Se creará si se
        // realiza un TRUNCATE, o sus páginas se cargarán bajo demanda con READ/WRITE.
    } else {
        log_error(worker_logger, "## Query %d: Storage devolvió error para TAG de '%s' a '%s'.", contexto->query_id, origen_file_tag, destino_file_tag);
        notificar_master_fin_query(contexto->query_id, true);
    }
    
    aplicar_retardo_memoria();
}

void execute_end_op(char **params, int param_count) {
    log_info(worker_logger, "## Query %d: Instrucción END ejecutada", contexto->query_id);
    // El ciclo principal ya maneja la finalización.
}