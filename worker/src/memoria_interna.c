#include "../include/memoria_interna.h"

void* espacio_memoria_principal;
t_marco* tabla_de_marcos;
t_dictionary* tabla_paginas_global;

//---------------------- INICIALIZACION/CREACION MEMORIA INTERNA ----------------------
void* inicializar_memoria_interna() {
    int cant_marcos = tam_memoria / tam_pagina;

    espacio_memoria_principal = malloc(tam_memoria);
    if (espacio_memoria_principal == NULL) {
        log_error(worker_logger, "Error al reservar memoria principal");
        return NULL;
    }

    tabla_de_marcos = malloc(cant_marcos * sizeof(t_marco));
    if (tabla_de_marcos == NULL) {
        log_error(worker_logger, "Error al reservar tabla de marcos");
        free(espacio_memoria_principal);
        return NULL;
    }

    for (int i = 0; i < cant_marcos; i++) {
        liberar_marco(i);  // Inicializa todos los marcos como libres
    }

    tabla_paginas_global = dictionary_create();
    if (tabla_paginas_global == NULL) {
        log_error(worker_logger, "Error al crear diccionario de tablas de páginas");
        free(espacio_memoria_principal);
        free(tabla_de_marcos);
        return NULL;
    }

    log_info(worker_logger, "[WORKER-MEM] Memoria interna inicializada - Tamaño total: %d bytes, Tamaño página: %d bytes, Cantidad marcos: %d",
             tam_memoria, tam_pagina, cant_marcos);

    return espacio_memoria_principal;
    
}

t_tabla_de_paginas* crear_tabla_paginas(char* file, char* tag, int cant_paginas) {
    char* file_tag_id = string_from_format("%s:%s", file, tag);
    // Verificar si ya existe
    if (dictionary_has_key(tabla_paginas_global, file_tag_id)) {
        log_warning(worker_logger, "[WORKER-MEM] Ya existe el file:tag %s en memoria", file_tag_id);
        free(file_tag_id);
        return NULL;
    }

    t_tabla_de_paginas* nueva_tabla = malloc(sizeof(t_tabla_de_paginas));
    nueva_tabla->file_tag_id = file_tag_id;
    nueva_tabla->cant_paginas = cant_paginas;
    nueva_tabla->paginas = malloc(cant_paginas * sizeof(t_pagina));

    // Inicializar todas las páginas
    for (int i = 0; i < cant_paginas; i++) {
        nueva_tabla->paginas[i].bit_presencia = false;
        nueva_tabla->paginas[i].bit_uso = false;
        nueva_tabla->paginas[i].bit_modificado = false;
        nueva_tabla->paginas[i].nro_marco = -1;
        nueva_tabla->paginas[i].timestamp_ultimo_uso = 0;
    }

    dictionary_put(tabla_paginas_global, nueva_tabla->file_tag_id, nueva_tabla);

    log_info(worker_logger, "[WORKER-MEM] Creada tabla de páginas para %s con %d páginas", 
             file_tag_id, cant_paginas);
    
    return nueva_tabla;
}



//----------------------- LIBERACION/DESTRUCCION MEMORIA INTERNA -----------------------
// Destruye una tabla de páginas específica
void destruir_tabla_paginas(t_tabla_de_paginas* tabla) {
    if (tabla) {
        for (int i = 0; i < tabla->cant_paginas; i++){
            if (tabla->paginas[i].bit_presencia){
                int nro_marco = tabla->paginas[i].nro_marco;
                liberar_marco(nro_marco);
            }            
        }
        free(tabla->paginas);
        free(tabla->file_tag_id);
        free(tabla);
    }
}

// Libera la tabla de páginas de un file:tag específico
void liberar_tabla_paginas_file_tag(char* file_tag_id) {
    t_tabla_de_paginas* tabla = dictionary_remove(tabla_paginas_global, file_tag_id);
    if (tabla) {
        destruir_tabla_paginas(tabla);
        log_info(worker_logger, "[WORKER-MEM] Liberada tabla de páginas para %s", file_tag_id);
    }
}

void liberar_memoria_interna() {
    dictionary_destroy_and_destroy_elements(tabla_paginas_global, (void*)destruir_tabla_paginas);
    
    // Liberar tabla de marcos
    if (tabla_de_marcos) {
        free(tabla_de_marcos);
        tabla_de_marcos = NULL;
    }

    // Liberar espacio de memoria principal
    if (espacio_memoria_principal) {
        free(espacio_memoria_principal);
        espacio_memoria_principal = NULL;
    }

    log_info(worker_logger, "[WORKER-MEM] Memoria interna liberada correctamente");
}

void liberar_marco(int nro_marco) {
    tabla_de_marcos[nro_marco].esta_libre = true;
    tabla_de_marcos[nro_marco].tabla_dueña = NULL;
    tabla_de_marcos[nro_marco].nro_pagina_dueña = -1;
}


//----------------------- FUNCIONES DE MEMORIA INTERNA -----------------------
void aplicar_retardo_memoria() {
    usleep(retardo_memoria * 1000);
}

int buscar_marco_libre(){
    int cant_marcos = tam_memoria / tam_pagina;
    for (int i = 0; i < cant_marcos; i++){
        if (tabla_de_marcos[i].esta_libre){
            return i;
        }
    }
    return -1; 
}

void ocupar_marco(int nro_marco, t_tabla_de_paginas* tabla, int nro_pagina) {
    tabla_de_marcos[nro_marco].esta_libre = false;
    tabla_de_marcos[nro_marco].tabla_dueña = (struct t_tabla_de_paginas*)tabla;
    tabla_de_marcos[nro_marco].nro_pagina_dueña = nro_pagina;
}

t_marco* obtener_marco_de_pagina(char* file_tag_id, int nro_pagina) {
    t_tabla_de_paginas* tabla = dictionary_get(tabla_paginas_global, file_tag_id);

    if (!tabla->paginas[nro_pagina].bit_presencia) {
        log_info(worker_logger, "[WORKER-MEM] Página %d no está en memoria", nro_pagina);
        return NULL;
    }

    int nro_marco = tabla->paginas[nro_pagina].nro_marco;
    
    // Actualizar metadatos de la página (para algoritmos de reemplazo)
    tabla->paginas[nro_pagina].bit_uso = true;
    tabla->paginas[nro_pagina].timestamp_ultimo_uso = time(NULL);
    
    return &tabla_de_marcos[nro_marco];
}

t_tabla_de_paginas* obtener_tabla_paginas(char* file, char* tag) {
    char* file_tag_id = string_from_format("%s:%s", file, tag);
    
    if (!dictionary_has_key(tabla_paginas_global, file_tag_id)) {
        log_error(worker_logger, "[WORKER-MEM] No existe tabla de páginas para %s", file_tag_id);
        return NULL;
    }
    return dictionary_get(tabla_paginas_global, file_tag_id);
}

bool crear_file_tag_en_memoria(char* file, char* tag, int tamanio) {

    int cant_paginas = (tamanio + tam_pagina - 1) / tam_pagina;
    t_tabla_de_paginas* tabla = crear_tabla_paginas(file, tag, cant_paginas);
    
    if (!tabla) {
        log_error(worker_logger, "[WORKER-MEM] Error al crear file:tag %s:%s en memoria", file, tag);
        return false;
    }
    
    log_info(worker_logger, "[WORKER-MEM] Creado file:tag %s:%s en memoria con %d páginas", 
             file, tag, cant_paginas);
    return true;
}
