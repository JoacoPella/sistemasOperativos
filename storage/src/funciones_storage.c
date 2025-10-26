#include "../include/funciones_storage.h"


int g_bitmap_fd;
t_bitarray *g_bitmap;
t_dictionary *g_hash_index;
pthread_mutex_t g_mutex_bitmap;
pthread_mutex_t g_mutex_hash_index;
pthread_mutex_t g_mutex_fs;
int g_worker_count = 0;
pthread_mutex_t g_mutex_worker_count;
int fs_size;
int block_size;
void *g_bitmap_data;

static void crear_archivo_metadata(const char *path_tag, const char *tamanio, const char *estado, const char *blocks)
{
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);
    config_set_value(config_metadata, "TAMAÑO", (char*)tamanio);
    config_set_value(config_metadata, "ESTADO", (char*)estado);
    config_set_value(config_metadata, "BLOCKS", (char*)blocks);
    config_save(config_metadata);
    config_destroy(config_metadata);
    free(path_metadata);
}

static char* reconstruir_string_de_bloques(char** array_bloques) {
    char* bloques_str = string_new();
    string_append(&bloques_str, "[");

    if (array_bloques != NULL && array_bloques[0] != NULL) {
        for (int i = 0; array_bloques[i] != NULL; i++) {
            string_append(&bloques_str, array_bloques[i]);
            if (array_bloques[i+1] != NULL) {
                string_append(&bloques_str, ",");
            }
        }
    }

    string_append(&bloques_str, "]");
    return bloques_str;
}

static void formatear_filesystem(const char* punto_montaje, int fs_size, int block_size)
{
    log_debug(storage_logger, "[STORAGE] Iniciando formateo del File System");

    // 1. Limpiar y crear directorios base
    char *comando_limpieza = string_from_format("rm -rf %s/files %s/physical_blocks %s/bitmap.bin %s/blocks_hash_index.config", punto_montaje, punto_montaje, punto_montaje, punto_montaje);
    system(comando_limpieza);
    free(comando_limpieza);

    char *path_directorio_files = string_from_format("%s/files", punto_montaje);
    char *path_directorio_bloques = string_from_format("%s/physical_blocks", punto_montaje);
    mkdir(path_directorio_files, 0777);
    mkdir(path_directorio_bloques, 0777);

    int cantidad_bloques = fs_size / block_size;

    // 2. Crear bitmap.bin
    char *path_bitmap = string_from_format("%s/bitmap.bin", punto_montaje);
    int tamanio_bitmap = cantidad_bloques / 8;
    int fd_bitmap = open(path_bitmap, O_RDWR | O_CREAT, 0664);
    ftruncate(fd_bitmap, tamanio_bitmap);
    close(fd_bitmap);
    log_info(storage_logger, "Bitmap creado en %s (Tamaño: %d bytes)", path_bitmap, tamanio_bitmap);

    // 3. Crear blocks_hash_index.config
    char *path_indice_hashes = string_from_format("%s/blocks_hash_index.config", punto_montaje);
    FILE *filepath_file_indice_hashes = fopen(path_indice_hashes, "w");
    fclose(filepath_file_indice_hashes);
    log_info(storage_logger, "Índice de hashes creado en %s", path_indice_hashes);

    // 4. Crear filepath_files de bloques físicos
    void *buffer_ceros = calloc(1, block_size);
    for (int i = 0; i < cantidad_bloques; i++)
    {
        char *path_bloque = string_from_format("%s/block%04d.dat", path_directorio_bloques, i);
        FILE *f_bloque = fopen(path_bloque, "wb");
        if (f_bloque == NULL) {
            log_error(storage_logger, "Error al crear el bloque físico: %s", path_bloque);
            // Liberar memoria y salir o manejar el error de forma adecuada
            free(path_bloque);
            free(buffer_ceros);
            // ... (liberar otras variables)
            exit(EXIT_FAILURE);
        }
        fwrite(buffer_ceros, 1, block_size, f_bloque);
        fclose(f_bloque);
        free(path_bloque);
    }
    free(buffer_ceros);
    log_info(storage_logger, "%d bloques físicos creados en %s", cantidad_bloques, path_directorio_bloques);

    // 5. Crear initial_file
    // 5.1. Crear estructura de directorios
    char *path_initial_file = string_from_format("%s/initial_file", path_directorio_files);
    char *path_tag_base = string_from_format("%s/BASE", path_initial_file);
    char *path_bloques_logicos_base = string_from_format("%s/logical_blocks", path_tag_base);
    mkdir(path_initial_file, 0777);
    mkdir(path_tag_base, 0777);
    mkdir(path_bloques_logicos_base, 0777);

    // 5.2. Escribir '0's en el bloque físico 0
    char *path_bloque_cero = string_from_format("%s/block0000.dat", path_directorio_bloques);
    FILE *f_bloque_cero = fopen(path_bloque_cero, "wb");
    if (f_bloque_cero == NULL) {
        log_error(storage_logger, "Error al abrir para escribir el bloque físico 0: %s", path_bloque_cero);
        exit(EXIT_FAILURE);
    }
    void *contenido_inicial = malloc(block_size);
    if (contenido_inicial == NULL) {
        log_error(storage_logger, "Error de malloc para el contenido inicial del bloque 0");
        fclose(f_bloque_cero);
        exit(EXIT_FAILURE);
    }
    memset(contenido_inicial, '0', block_size);
    fwrite(contenido_inicial, 1, block_size, f_bloque_cero);
    fclose(f_bloque_cero);

    // 5.3. Crear metadata.config
    char *tamanio_bloque_str = string_itoa(block_size);
    crear_archivo_metadata(path_tag_base, tamanio_bloque_str, "COMMITED", "[0]");
    free(tamanio_bloque_str);

    // 5.4. Crear hard link
    char *path_hard_link_base = string_from_format("%s/000000.dat", path_bloques_logicos_base);
    link(path_bloque_cero, path_hard_link_base);

    // 5.5. Actualizar índice de hashes
    char *hash_bloque_cero = crypto_md5(contenido_inicial, block_size);
    t_config *config_hashes = config_create(path_indice_hashes);
    if (config_hashes == NULL) {
        log_error(storage_logger, "Error crítico al crear/leer el config de hashes en %s", path_indice_hashes);
        exit(EXIT_FAILURE);
    }
    config_set_value(config_hashes, hash_bloque_cero, "block0000");
    config_save(config_hashes);
    config_destroy(config_hashes);
    free(hash_bloque_cero);

    log_info(storage_logger, "initial_file:BASE creado y confirmado.");

    free(contenido_inicial);
    free(path_directorio_files);
    free(path_directorio_bloques);
    free(path_bitmap);
    free(path_indice_hashes);
    free(path_initial_file);
    free(path_tag_base);
    free(path_bloques_logicos_base);
    free(path_bloque_cero);
    free(path_hard_link_base);

    log_info(storage_logger, "Formateo completado.");
}

static void cargar_filesystem()
{
    // 1. Mapear 'bitmap.bin' a memoria y crear el t_bitarray.
    char *path_bitmap = string_from_format("%s/bitmap.bin", punto_montaje);
    g_bitmap_fd = open(path_bitmap, O_RDWR);

    struct stat info_bitmap;
    fstat(g_bitmap_fd, &info_bitmap);

    g_bitmap_data = mmap(NULL, info_bitmap.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, g_bitmap_fd, 0);

    if (g_bitmap_data == MAP_FAILED)
    {
        log_error(storage_logger, "Error crítico: no se pudo mapear bitmap.bin a memoria");
        close(g_bitmap_fd);
        free(path_bitmap);
        exit(EXIT_FAILURE);
    }

    g_bitmap = bitarray_create_with_mode(g_bitmap_data, info_bitmap.st_size, LSB_FIRST);
    log_info(storage_logger, "Bitmap mapeado a memoria correctamente.");
    free(path_bitmap);

    // 2. Cargar 'blocks_hash_index.config' en el diccionario en memoria g_hash_index.
    char *path_indice_hashes = string_from_format("%s/blocks_hash_index.config", punto_montaje);
    FILE* f_hashes = fopen(path_indice_hashes, "r");
    if (f_hashes != NULL) {
        char* line = NULL;
        size_t len = 0;
        ssize_t read;

        while ((read = getline(&line, &len, f_hashes)) != -1) {
            // Eliminar el salto de línea
            if (line[read - 1] == '\n') {
                line[read - 1] = '\0';
            }
            
            char** parts = string_split(line, "=");
            if (parts[0] && parts[1]) {
                char* hash_actual = parts[0];
                char* nombre_bloque = parts[1];
                
                int *numero_bloque = malloc(sizeof(int));
                sscanf(nombre_bloque, "block%d", numero_bloque);
                dictionary_put(g_hash_index, hash_actual, numero_bloque);
            }
            string_array_destroy(parts);
        }
        fclose(f_hashes);
        if (line) free(line);

        log_info(storage_logger, "Índice de hashes cargado en memoria: %d entradas.", dictionary_size(g_hash_index));
    } else {
        log_warning(storage_logger, "No se encontró o no se pudo leer 'blocks_hash_index.config'. Se asume vacío.");
    }
    free(path_indice_hashes);
}

void inicializar_filesystem(const char* punto_montaje_config, const char* fresh_start)
{
    pthread_mutex_init(&g_mutex_bitmap, NULL);
    pthread_mutex_init(&g_mutex_hash_index, NULL);
    pthread_mutex_init(&g_mutex_fs, NULL);
    pthread_mutex_init(&g_mutex_worker_count, NULL);

    g_hash_index = dictionary_create();

    // Leer superbloque para obtener los tamaños del FS. Usamos el parámetro, no la global.
    char *path_superbloque = string_from_format("%s/superblock.config", punto_montaje_config);
    t_config *config_superbloque = config_create(path_superbloque);
    if (config_superbloque == NULL)
    {
        log_error(storage_logger, "Error crítico: no se pudo leer superblock.config en %s", path_superbloque);
        exit(EXIT_FAILURE);
    }
    fs_size = config_get_int_value(config_superbloque, "FS_SIZE");
    block_size = config_get_int_value(config_superbloque, "BLOCK_SIZE");
    log_info(storage_logger, "Superbloque leído - FS_SIZE: %d, BLOCK_SIZE: %d", fs_size, block_size);
    config_destroy(config_superbloque);
    free(path_superbloque);

    bool es_fresh_start = string_equals_ignore_case((char*)fresh_start, "TRUE");

    if (es_fresh_start)
    {
        formatear_filesystem(punto_montaje_config, fs_size, block_size);
        cargar_filesystem(); // Cargar las estructuras recién creadas en memoria
    }
    else
    {
        cargar_filesystem(); // Cargar las estructuras existentes
    }

    log_info(storage_logger, "Estructuras del File System inicializadas en memoria.");
}

void destruir_filesystem()
{
    pthread_mutex_destroy(&g_mutex_bitmap);
    pthread_mutex_destroy(&g_mutex_hash_index);
    pthread_mutex_destroy(&g_mutex_fs);
    pthread_mutex_destroy(&g_mutex_worker_count);

    // Liberar bitmap
    if (g_bitmap != NULL)
    {
        munmap(g_bitmap_data, g_bitmap->size);
        bitarray_destroy(g_bitmap);
        close(g_bitmap_fd);
    }

    // Liberar diccionario de hashes y sus elementos (los int*)
    dictionary_destroy_and_destroy_elements(g_hash_index, free);

    log_info(storage_logger, "Estructuras del File System liberadas.");
}

//========================== FUNCIONES DE STORAGE ======================

void parse_file_tag(const char *file_tag_str, char **file, char **tag)
{
    char *copia = strdup(file_tag_str);
    *file = strdup(strtok(copia, ":"));
    *tag = strdup(strtok(NULL, ":"));
    free(copia);
}

op_code create_file(const char *file_name, const char *tag_name)
{
    char *path_file = string_from_format("%s/files/%s", punto_montaje, file_name);
    char *path_tag = string_from_format("%s/%s", path_file, tag_name);
    op_code resultado;

    pthread_mutex_lock(&g_mutex_fs);

    struct stat info_tag = {0};
    if (stat(path_tag, &info_tag) == 0)
    {
        resultado = STORAGE_ERROR_FILE_PREEXISTENTE;
    }
    else
    {
        mkdir(path_file, 0777);
        mkdir(path_tag, 0777);
        char *path_bloques_logicos = string_from_format("%s/logical_blocks", path_tag);
        mkdir(path_bloques_logicos, 0777);

        crear_archivo_metadata(path_tag, "0", "WORK_IN_PROGRESS", "[]");
        resultado = STORAGE_OK;

        free(path_bloques_logicos);
    }

    pthread_mutex_unlock(&g_mutex_fs);

    free(path_file);
    free(path_tag);

    return resultado;
}

static int contar_referencias_a_bloque_fisico(int nro_bloque_fisico)
{
    // Contar hard links usando el campo st_nlink de la estructura stat
    char *path_bloque_fisico = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_fisico);
    struct stat info_bloque_fisico;

    if (stat(path_bloque_fisico, &info_bloque_fisico) == -1)
    {
        log_error(storage_logger, "No se pudo hacer stat sobre el bloque físico %d", nro_bloque_fisico);
        free(path_bloque_fisico);
        return 0;
    }

    free(path_bloque_fisico);

    // st_nlink cuenta todas las referencias, incluyendo el archivo original en /physical_blocks.
    return info_bloque_fisico.st_nlink - 1;
}

op_code truncate_file(const char *file_name, const char *tag_name, int nuevo_tamanio)
{
    char *path_tag = string_from_format("%s/files/%s/%s", punto_montaje, file_name, tag_name);
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    op_code resultado;

    pthread_mutex_lock(&g_mutex_fs);

    t_config *config_metadata = config_create(path_metadata);
    if (config_metadata == NULL)
    {
        resultado = STORAGE_ERROR_FILE_INEXISTENTE;
    }
    else
    {
        char *estado = config_get_string_value(config_metadata, "ESTADO");
        if (string_equals_ignore_case(estado, "COMMITED"))
        {
            resultado = STORAGE_ERROR_ESCRITURA_NO_PERMITIDA;
        }
        else
        {
            int tamanio_actual = config_get_int_value(config_metadata, "TAMAÑO");
            int bloques_actuales = (tamanio_actual == 0) ? 0 : ((tamanio_actual - 1) / block_size + 1);
            int bloques_nuevos = (nuevo_tamanio == 0) ? 0 : ((nuevo_tamanio - 1) / block_size + 1);

            char **array_bloques = config_get_array_value(config_metadata, "BLOCKS");

            if (bloques_nuevos > bloques_actuales)
            {
                char *path_bloque_cero = string_from_format("%s/physical_blocks/block0000.dat", punto_montaje);
                for (int i = bloques_actuales; i < bloques_nuevos; i++)
                {
                    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);
                    link(path_bloque_cero, path_bloque_logico);
                    string_array_push(&array_bloques, strdup("0"));
                    free(path_bloque_logico);
                }
                free(path_bloque_cero);
            }
            else if (bloques_nuevos < bloques_actuales)
            {
                for (int i = bloques_actuales - 1; i >= bloques_nuevos; i--)
                {
                    char *nro_bloque_fisico_str = array_bloques[i];
                    int nro_bloque_fisico = atoi(nro_bloque_fisico_str);

                    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);
                    unlink(path_bloque_logico);
                    free(path_bloque_logico);

                    if (contar_referencias_a_bloque_fisico(nro_bloque_fisico) == 0)
                    {
                        pthread_mutex_lock(&g_mutex_bitmap);
                        bitarray_clean_bit(g_bitmap, nro_bloque_fisico);
                        pthread_mutex_unlock(&g_mutex_bitmap);
                        log_debug(storage_logger, "Bloque físico %d liberado.", nro_bloque_fisico);
                    }
                    free(string_array_pop(array_bloques));
                }
            }

            // Reconstruir el string del array de bloques
            char* bloques_str = reconstruir_string_de_bloques(array_bloques);
            char *nuevo_tamanio_str = string_itoa(nuevo_tamanio);
            config_set_value(config_metadata, "TAMAÑO", nuevo_tamanio_str);
            config_set_value(config_metadata, "BLOCKS", bloques_str);
            config_save(config_metadata);

            free(nuevo_tamanio_str);
            free(bloques_str);
            string_array_destroy(array_bloques);

            resultado = STORAGE_OK;
        }
        config_destroy(config_metadata);
    }

    pthread_mutex_unlock(&g_mutex_fs);

    free(path_tag);
    free(path_metadata);

    return resultado;
}

static int buscar_bloque_libre()
{
    pthread_mutex_lock(&g_mutex_bitmap);
    int cantidad_bloques = fs_size / block_size;
    
    for (int i = 0; i < cantidad_bloques; i++)
    {
        if (!bitarray_test_bit(g_bitmap, i))
        {
            bitarray_set_bit(g_bitmap, i);
            pthread_mutex_unlock(&g_mutex_bitmap);
            return i;
        }
    }
    pthread_mutex_unlock(&g_mutex_bitmap);
    return -1; // No hay bloques libres
}

static int validar_acceso_a_bloque(const char* file_name, const char* tag_name, int nro_bloque_logico, bool es_escritura, op_code* resultado) {
    char* path_tag = string_from_format("%s/files/%s/%s", punto_montaje, file_name, tag_name);
    char* path_metadata = string_from_format("%s/metadata.config", path_tag);
    int nro_bloque_fisico = -1;

    t_config* config_metadata = config_create(path_metadata);
    if (config_metadata == NULL) {
        *resultado = STORAGE_ERROR_FILE_INEXISTENTE;
    } else {
        char* estado = config_get_string_value(config_metadata, "ESTADO");
        int tamanio_archivo = config_get_int_value(config_metadata, "TAMAÑO");
        int bloques_totales = (tamanio_archivo == 0) ? 0 : ((tamanio_archivo - 1) / block_size + 1);

        if (es_escritura && string_equals_ignore_case(estado, "COMMITED")) {
            *resultado = STORAGE_ERROR_ESCRITURA_NO_PERMITIDA;
        } else if (nro_bloque_logico >= bloques_totales) {
            *resultado = es_escritura ? STORAGE_ERROR_ESCRITURA_FUERA_LIMITE : STORAGE_ERROR_LECTURA_FUERA_LIMITE;
        } else {
            char** array_bloques = config_get_array_value(config_metadata, "BLOCKS");
            nro_bloque_fisico = atoi(array_bloques[nro_bloque_logico]);
            string_array_destroy(array_bloques);
            *resultado = STORAGE_OK;
        }
        config_destroy(config_metadata);
    }

    free(path_tag);
    free(path_metadata);
    return nro_bloque_fisico;
}

op_code write_block(const char *file_name, const char *tag_name, int nro_bloque_logico, void *buffer)
{
    op_code resultado;
    pthread_mutex_lock(&g_mutex_fs);

    int nro_bloque_fisico_actual = validar_acceso_a_bloque(file_name, tag_name, nro_bloque_logico, true, &resultado);

    if (resultado == STORAGE_OK) {
        // Lógica de Copy-on-Write (CoW)
        if (contar_referencias_a_bloque_fisico(nro_bloque_fisico_actual) > 0) {
            int nro_bloque_fisico_nuevo = buscar_bloque_libre();
            if (nro_bloque_fisico_nuevo == -1) {
                resultado = STORAGE_ERROR_ESPACIO_INSUFICIENTE;
            } else {
                char* path_tag = string_from_format("%s/files/%s/%s", punto_montaje, file_name, tag_name);
                char* path_metadata = string_from_format("%s/metadata.config", path_tag);

                // Escribir en el nuevo bloque
                char *path_bloque_nuevo = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_fisico_nuevo);
                FILE *f_nuevo = fopen(path_bloque_nuevo, "wb");
                fwrite(buffer, 1, block_size, f_nuevo);
                fclose(f_nuevo);
                
                // Actualizar hard link
                char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, nro_bloque_logico);
                unlink(path_bloque_logico);
                link(path_bloque_nuevo, path_bloque_logico);
                free(path_bloque_logico);
                free(path_bloque_nuevo);

                // Actualizar metadata
                t_config* config_metadata = config_create(path_metadata);
                char** array_bloques = config_get_array_value(config_metadata, "BLOCKS");
                free(array_bloques[nro_bloque_logico]);
                array_bloques[nro_bloque_logico] = string_itoa(nro_bloque_fisico_nuevo);
                char *bloques_str = reconstruir_string_de_bloques(array_bloques);
                config_set_value(config_metadata, "BLOCKS", bloques_str);
                config_save_in_file(config_metadata, path_metadata);
                config_destroy(config_metadata);
                string_array_destroy(array_bloques);
                free(bloques_str);
                free(path_tag);
                free(path_metadata);
            }
        } else { // Escritura in-place
            char *path_bloque_actual = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_fisico_actual);
            FILE *f_actual = fopen(path_bloque_actual, "wb");
            fwrite(buffer, 1, block_size, f_actual);
            fclose(f_actual);
            free(path_bloque_actual);
            resultado = STORAGE_OK;
        }
    }
    pthread_mutex_unlock(&g_mutex_fs);
    return resultado;
}

op_code read_block(const char *file_name, const char *tag_name, int nro_bloque_logico, void **buffer_lectura)
{
    op_code resultado;
    pthread_mutex_lock(&g_mutex_fs);

    int nro_bloque_fisico = validar_acceso_a_bloque(file_name, tag_name, nro_bloque_logico, false, &resultado);

    if (resultado == STORAGE_OK) {
        char *path_bloque_fisico = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_fisico);
        FILE *f = fopen(path_bloque_fisico, "rb");
        if (f) {
            *buffer_lectura = malloc(block_size);
            fread(*buffer_lectura, 1, block_size, f);
            fclose(f);
            resultado = STORAGE_OK;
        } else {
            log_error(storage_logger, "Error crítico al intentar leer el bloque físico %d", nro_bloque_fisico);
            resultado = STORAGE_ERROR;
        }
        free(path_bloque_fisico);
    }
    pthread_mutex_unlock(&g_mutex_fs);
    return resultado;
}

op_code delete_tag(const char *file_name, const char *tag_name)
 {
    if (string_equals_ignore_case((char*)file_name, "initial_file") && string_equals_ignore_case((char*)tag_name, "BASE")) {
        log_error(storage_logger, "Error DELETE: No se puede eliminar el initial_file:BASE.");
        return STORAGE_ERROR; 
    }

    char* path_tag = string_from_format("%s/files/%s/%s", punto_montaje, file_name, tag_name);
    char* path_metadata = string_from_format("%s/metadata.config", path_tag);
    op_code resultado;

    pthread_mutex_lock(&g_mutex_fs);

    t_config* config_metadata = config_create(path_metadata);
    if (config_metadata == NULL) {
        resultado = STORAGE_ERROR_TAG_INEXISTENTE;
    } else {
        char** array_bloques = config_get_array_value(config_metadata, "BLOCKS");
        int cant_bloques = string_array_size(array_bloques);

        for (int i = 0; i < cant_bloques; i++) {
            int nro_bloque_fisico = atoi(array_bloques[i]);
            char* path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);
            
            if (contar_referencias_a_bloque_fisico(nro_bloque_fisico) == 1) {
                 pthread_mutex_lock(&g_mutex_bitmap);
                 bitarray_clean_bit(g_bitmap, nro_bloque_fisico);
                 pthread_mutex_unlock(&g_mutex_bitmap);
                 log_debug(storage_logger, "Bloque físico %d liberado al eliminar tag.", nro_bloque_fisico);
            }
            unlink(path_bloque_logico);
            free(path_bloque_logico);
        }
        string_array_destroy(array_bloques);
        config_destroy(config_metadata);

        char* comando_borrado = string_from_format("rm -rf %s", path_tag);
        system(comando_borrado);
        free(comando_borrado);

        resultado = STORAGE_OK;
    }

    pthread_mutex_unlock(&g_mutex_fs);
    free(path_tag);
    free(path_metadata);
    return resultado;
}                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 

op_code tag_file(const char *origen_file, const char *origen_tag, const char *destino_file, const char *destino_tag)
 {
    char* path_origen = string_from_format("%s/files/%s/%s", punto_montaje, origen_file, origen_tag);
    char* path_destino = string_from_format("%s/files/%s/%s", punto_montaje, destino_file, destino_tag);
    op_code resultado;

    pthread_mutex_lock(&g_mutex_fs);

    struct stat st_origen = {0};
    struct stat st_destino = {0};

    if (stat(path_origen, &st_origen) == -1) {
        resultado = STORAGE_ERROR_TAG_INEXISTENTE;
    } else if (stat(path_destino, &st_destino) == 0) {
        resultado = STORAGE_ERROR_FILE_PREEXISTENTE;
    } else {
        char* path_destino_file = string_from_format("%s/files/%s", punto_montaje, destino_file);
        mkdir(path_destino_file, 0777); // Crear directorio del file destino si no existe

        char* comando_copia = string_from_format("cp -r %s %s", path_origen, path_destino);
        system(comando_copia);
        free(comando_copia);

        // Modificar metadata del destino
        char* path_metadata_destino = string_from_format("%s/metadata.config", path_destino);
        t_config* config_destino = config_create(path_metadata_destino);
        config_set_value(config_destino, "ESTADO", "WORK_IN_PROGRESS");
        config_save(config_destino);
        config_destroy(config_destino);

        free(path_destino_file);
        free(path_metadata_destino);
        resultado = STORAGE_OK;
    }

    pthread_mutex_unlock(&g_mutex_fs);
    free(path_origen);
    free(path_destino);
    return resultado;
}

op_code commit_tag(const char *file_name, const char *tag_name)
 {
    char* path_tag = string_from_format("%s/files/%s/%s", punto_montaje, file_name, tag_name);
    char* path_metadata = string_from_format("%s/metadata.config", path_tag);
    op_code resultado;

    pthread_mutex_lock(&g_mutex_fs);

    t_config* config_metadata = config_create(path_metadata);
    if (config_metadata == NULL) {
        resultado = STORAGE_ERROR_TAG_INEXISTENTE;
    } else {
        char* estado = config_get_string_value(config_metadata, "ESTADO");
        if (string_equals_ignore_case(estado, "COMMITED")) {
            resultado = STORAGE_OK; // Ya está confirmado, no hacer nada.
        } else {
            char** array_bloques = config_get_array_value(config_metadata, "BLOCKS");
            void* buffer_lectura = malloc(block_size);

            for (int i = 0; array_bloques[i] != NULL; i++) {
                int nro_bloque_actual = atoi(array_bloques[i]);
                char* path_bloque_actual = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_actual);

                FILE* f = fopen(path_bloque_actual, "rb");
                fread(buffer_lectura, 1, block_size, f);
                fclose(f);

                char* hash_actual = crypto_md5(buffer_lectura, block_size);

                pthread_mutex_lock(&g_mutex_hash_index);
                if (dictionary_has_key(g_hash_index, hash_actual)) {
                    // Deduplicar: El contenido ya existe
                    int* nro_bloque_existente_ptr = dictionary_get(g_hash_index, hash_actual);
                    int nro_bloque_existente = *nro_bloque_existente_ptr;

                    if (nro_bloque_actual != nro_bloque_existente) {
                        char* path_bloque_existente = string_from_format("%s/physical_blocks/block%04d.dat", punto_montaje, nro_bloque_existente);
                        char* path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);
                        
                        unlink(path_bloque_logico);
                        link(path_bloque_existente, path_bloque_logico);

                        if (contar_referencias_a_bloque_fisico(nro_bloque_actual) == 0) {
                            pthread_mutex_lock(&g_mutex_bitmap);
                            bitarray_clean_bit(g_bitmap, nro_bloque_actual);
                            pthread_mutex_unlock(&g_mutex_bitmap);
                        }
                        free(array_bloques[i]);
                        array_bloques[i] = string_itoa(nro_bloque_existente);
                        free(path_bloque_existente);
                        free(path_bloque_logico);
                    }
                } else {
                    // Contenido nuevo: agregar al índice de hashes
                    int* nro_bloque_ptr = malloc(sizeof(int));
                    *nro_bloque_ptr = nro_bloque_actual;
                    dictionary_put(g_hash_index, hash_actual, nro_bloque_ptr);
                    // TODO: Persistir este cambio en blocks_hash_index.config
                }
                pthread_mutex_unlock(&g_mutex_hash_index);
                free(hash_actual);
                free(path_bloque_actual);
            }
            free(buffer_lectura);

            char *bloques_str = reconstruir_string_de_bloques(array_bloques);
            config_set_value(config_metadata, "BLOCKS", bloques_str);
            config_set_value(config_metadata, "ESTADO", "COMMITED");
            config_save(config_metadata);
            free(bloques_str);
            string_array_destroy(array_bloques);
            resultado = STORAGE_OK;
        }
        config_destroy(config_metadata);
    }

    pthread_mutex_unlock(&g_mutex_fs);
    free(path_tag);
    free(path_metadata);
    return resultado;
}
