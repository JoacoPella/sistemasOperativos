#include "../include/query_interpreter.h"

void run_query_cycle()
{
    while (contexto->pc < list_size(contexto->instrucciones) && !contexto->interrupcion)
    {
        char *linea = list_get(contexto->instrucciones, contexto->pc);

        char *linea_dup = strdup(linea);
        char *opcode_str = strtok(linea_dup, " ");
        log_info(worker_logger, "## Query %d: FETCH - Program Counter: %d - %s", contexto->query_id, contexto->pc, opcode_str);
        free(linea_dup);

        t_opcode opcode = parse_opcode(linea);
        if (opcode == INVALID)
        {
            log_error(worker_logger, "Query %d: Instrucción inválida en PC %d: %s", contexto->query_id, contexto->pc, linea);
            break;
        }

        int param_count = 0;
        char **params = parse_params(linea, &param_count);

        ejecutar_instruccion(opcode, params, param_count);
        // Parse opcode para log (ya tienes parse_opcode)
        char *linea_dup = strdup(linea);
        char *opcode_str = strtok(linea_dup, " ");
        log_info(worker_logger, "## Query %d: - Instrucción realizada: %s", contexto->query_id, opcode_str);
        free(linea_dup);

        liberar_params(params, param_count);

        if (opcode == END_OP)
        {
            log_info(worker_logger, "Query %d: Instrucción END ejecutada, finalizando ejecución.", contexto->query_id);
            break;
        }

        // Parse opcode para log (ya tienes parse_opcode)
        char *linea_dup = strdup(linea);
        char *opcode_str = strtok(linea_dup, " ");
        log_info(worker_logger, "## Query %d: - Instrucción realizada: %s", contexto->query_id, opcode_str);
        free(linea_dup);

        contexto->pc++;
    }

    if (contexto->interrupcion)
    {
        log_info(worker_logger, "Query %d: Ejecución interrumpida por desalojo.", contexto->query_id);
    }

    if (!contexto->interrupcion)
    {
        notificar_master_fin_query(contexto->query_id);
    }
}

// Función pública para iniciar la ejecución de la Query
void ejecutar_query(const char *path_query, int query_id, int pc_inicial, const char *path_base_queries)
{
    // Construir path completo
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", path_base_queries, path_query);

    // Crear contexto
    contexto = malloc(sizeof(t_query_context));
    contexto->query_id = query_id;
    contexto->pc = pc_inicial;
    contexto->interrupcion = false;

    // Cargar instrucciones
    contexto->instrucciones = cargar_instrucciones(full_path);
    if (contexto->instrucciones == NULL || list_is_empty(contexto->instrucciones))
    {
        log_error(worker_logger, "Query %d: No se pudo cargar instrucciones o archivo vacío: %s", query_id, full_path);
        notificar_master_fin_query(query_id);
        liberar_contexto();
        return;
    }

    log_info(worker_logger, "Query %d: Iniciando ejecución desde PC %d", query_id, pc_inicial);

    // Ciclo de instrucción
    while (contexto->pc < list_size(contexto->instrucciones) && !contexto->interrupcion)
    {
        char *linea = list_get(contexto->instrucciones, contexto->pc);

        // Log FETCH
        char *linea_dup = strdup(linea);
        char *opcode_str = strtok(linea_dup, " ");
        log_info(worker_logger, "## Query %d: FETCH - Program Counter: %d - %s", contexto->query_id, contexto->pc, opcode_str);
        free(linea_dup);

        // Parsear opcode
        t_opcode opcode = parse_opcode(linea);
        if (opcode == INVALID)
        {
            log_error(worker_logger, "Query %d: Instrucción inválida en PC %d: %s", contexto->query_id, contexto->pc, linea);
            break;
        }

        // Parsear parámetros
        int param_count = 0;
        char **params = parse_params(linea, &param_count);

        // Ejecutar instrucción
        ejecutar_instruccion(opcode, params, param_count);

        // Liberar parámetros
        liberar_params(params, param_count);

        // Si la instrucción fue END, terminamos el ciclo
        if (opcode == END_OP)
        {
            log_info(worker_logger, "Query %d: Instrucción END ejecutada, finalizando ejecución.", contexto->query_id);
            break;
        }

        contexto->pc++;
    }

    if (contexto->interrupcion)
    {
        log_info(worker_logger, "Query %d: Ejecución interrumpida por desalojo.", contexto->query_id);
    }

    // Notificar al Master que la Query terminó (si no fue interrumpida)
    if (!contexto->interrupcion)
    {
        notificar_master_fin_query(contexto->query_id);
    }

    liberar_contexto();
}

//====================================
//======= FUNCIONES AUXILIARES =======
//====================================
t_list *cargar_instrucciones(const char *full_path)
{
    t_list *lista = list_create();
    FILE *file = fopen(full_path, "r");
    if (file == NULL)
    {
        log_error(worker_logger, "Error abriendo archivo de Query: %s", full_path);
        return lista;
    }
    char *linea = NULL;
    size_t len = 0;
    while (getline(&linea, &len, file) != -1)
    {
        string_trim(&linea);
        if (strlen(linea) > 0)
        {
            list_add(lista, strdup(linea));
        }
    }
    free(linea);
    fclose(file);
    return lista;
}

t_opcode parse_opcode(const char *linea)
{
    char *copia = strdup(linea);
    char *primera_palabra = strtok(copia, " ");
    if (primera_palabra == NULL)
    {
        free(copia);
        return INVALID;
    }
    t_opcode opcode = INVALID;
    if (string_equals_ignore_case(primera_palabra, "CREATE"))
        opcode = CREATE;
    else if (string_equals_ignore_case(primera_palabra, "TRUNCATE"))
        opcode = TRUNCATE;
    else if (string_equals_ignore_case(primera_palabra, "WRITE"))
        opcode = WRITE;
    else if (string_equals_ignore_case(primera_palabra, "READ"))
        opcode = READ;
    else if (string_equals_ignore_case(primera_palabra, "TAG"))
        opcode = TAG;
    else if (string_equals_ignore_case(primera_palabra, "COMMIT"))
        opcode = COMMIT;
    else if (string_equals_ignore_case(primera_palabra, "FLUSH"))
        opcode = FLUSH;
    else if (string_equals_ignore_case(primera_palabra, "DELETE"))
        opcode = DELETE;
    else if (string_equals_ignore_case(primera_palabra, "END"))
        opcode = END_OP;
    free(copia);
    return opcode;
}

char **parse_params(const char *linea, int *param_count)
{
    *param_count = 0;
    char **params = NULL;
    char *copia = strdup(linea);
    char *token = strtok(copia, " "); // opcode
    token = strtok(NULL, " ");        // primer parámetro

    // Para WRITE, el tercer parámetro es todo lo que queda (contenido con espacios)
    bool es_write = false;
    char *copia_opcode = strdup(linea);
    char *op = strtok(copia_opcode, " ");
    if (op != NULL && string_equals_ignore_case(op, "WRITE"))
    {
        es_write = true;
    }
    free(copia_opcode);

    while (token != NULL)
    {
        (*param_count)++;
        if (es_write && *param_count == 3)
        {
            // Tomar todo lo que queda en la línea como un solo parámetro
            char *resto = strstr(linea, token);
            params = realloc(params, sizeof(char *) * (*param_count));
            params[*param_count - 1] = strdup(resto);
            break;
        }
        else
        {
            params = realloc(params, sizeof(char *) * (*param_count));
            params[*param_count - 1] = strdup(token);
            token = strtok(NULL, " ");
        }
    }
    free(copia);
    return params;
}

void liberar_params(char **params, int param_count)
{
    for (int i = 0; i < param_count; i++)
    {
        free(params[i]);
    }
    free(params);
}

void ejecutar_instruccion(t_opcode opcode, char **params, int param_count)
{
    switch (opcode)
    {
    case CREATE:
        execute_create(params, param_count);
        break;
    case TRUNCATE:
        execute_truncate(params, param_count);
        break;
    case WRITE:
        execute_write(params, param_count);
        break;
    case READ:
        execute_read(params, param_count);
        break;
    case TAG:
        execute_tag(params, param_count);
        break;
    case COMMIT:
        execute_commit(params, param_count);
        break;
    case FLUSH:
        execute_flush(params, param_count);
        break;
    case DELETE:
        execute_delete(params, param_count);
        break;
    case END_OP:
        execute_end_op(params, param_count);
        break;
    default:
        log_error(worker_logger, "Query %d: Opcode inválido en ejecución", contexto->query_id);
        break;
    }
}

void notificar_master_fin_query(int query_id, bool error)
{
    enviar_operacion(fd_conexion_master, error ? QUERY_ERROR : QUERY_FINALIZADA);
    enviar_entero(fd_conexion_master, worker_logger, query_id);
    log_info(worker_logger, "Query %d: Notificando al Master finalización%s.", query_id, error ? " con error" : "");
}


void liberar_contexto()
{
    if (contexto != NULL)
    {
        if (contexto->instrucciones != NULL)
        {
            for (int i = 0; i < list_size(contexto->instrucciones); i++)
            {
                free(list_get(contexto->instrucciones, i));
            }
            list_destroy(contexto->instrucciones);
        }
        free(contexto);
        contexto = NULL;
    }
}