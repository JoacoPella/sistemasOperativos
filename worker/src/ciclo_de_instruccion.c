#include "../include/ciclo_de_instruccion.h"

// Función para cargar instrucciones
t_list *cargar_instrucciones(char *full_path)
{
    t_list *lista = list_create();
    FILE *file = fopen(full_path, "r");
    if (file == NULL)
    {
        log_error(worker_logger, "Error abriendo Query file: %s", full_path);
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

// Parse opcode
t_opcode parse_opcode(char *linea)
{
    char *copia = strdup(linea);
    char *primera_palabra = strtok(copia, " ");
    if (primera_palabra == NULL)
    {
        free(copia);
        return INVALID;
    }
    if (string_equals_ignore_case(primera_palabra, "CREATE"))
    {
        free(copia);
        return CREATE;
    }
    if (string_equals_ignore_case(primera_palabra, "TRUNCATE"))
    {
        free(copia);
        return TRUNCATE;
    }
    if (string_equals_ignore_case(primera_palabra, "WRITE"))
    {
        free(copia);
        return WRITE;
    }
    if (string_equals_ignore_case(primera_palabra, "READ"))
    {
        free(copia);
        return READ;
    }
    if (string_equals_ignore_case(primera_palabra, "TAG"))
    {
        free(copia);
        return TAG;
    }
    if (string_equals_ignore_case(primera_palabra, "COMMIT"))
    {
        free(copia);
        return COMMIT;
    }
    if (string_equals_ignore_case(primera_palabra, "FLUSH"))
    {
        free(copia);
        return FLUSH;
    }
    if (string_equals_ignore_case(primera_palabra, "DELETE"))
    {
        free(copia);
        return DELETE;
    }
    if (string_equals_ignore_case(primera_palabra, "END"))
    {
        free(copia);
        return END_OP;
    }
    free(copia);
    return INVALID;
}

// Parse params (
char **parse_params(char *linea, int *param_count)
{
    *param_count = 0;
    char **params = NULL;
    char *copia = strdup(linea);
    char *token = strtok(copia, " ");
    token = strtok(NULL, " "); // Salta opcode
    while (token != NULL)
    {
        (*param_count)++;
        params = realloc(params, sizeof(char *) * (*param_count));
        params[*param_count - 1] = strdup(token);
        token = strtok(NULL, " ");
    }
    free(copia);
    return params;
}

// Stubs (ejemplos, agregá todos)
void execute_create(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: CREATE", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_truncate(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: TRUNCATE", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_write(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: WRITE", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_read(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: READ", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_tag(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: TAG", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_commit(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: COMMIT", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_flush(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: FLUSH", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_delete(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: DELETE", current_query_id);
    usleep(retardo_memoria * 1000);
}

void execute_end_op(char **params, int param_count)
{
    log_info(worker_logger, "## Query %d: - Instruccion realizada: END", current_query_id);
    usleep(retardo_memoria * 1000);
}

// Ciclo de instrucción principal
void run_query_cycle()
{
    while (pc < list_size(instrucciones) && !contexto->interrupcion)
    {
        char *linea = (char *)list_get(instrucciones, pc);
        char *opcode_str = strtok(strdup(linea), " ");
        log_info(worker_logger, "## Query %d: FETCH - Program Counter: %d - %s", contexto->query_id, pc, opcode_str);
        free(opcode_str);

        t_opcode opcode = parse_opcode(linea);
        if (opcode == INVALID)
        {
            log_error(worker_logger, "Instrucción inválida en PC %d: %s", pc, linea);
            break;
        }

        int param_count = 0;
        char **params = parse_params(linea, &param_count);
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
        case INVALID:
            break;
        default:
            log_error(worker_logger, "error en la instruccion");
            break;
        }

        for (int i = 0; i < param_count; i++)
        {
            free(params[i]);
        }
        free(params);
        pc++;
    }
}