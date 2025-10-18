#include "../include/atender_master.h"

void* atender_master(void* args) {
    int fd_master;
    int op;

    while (1) {
        op = recibir_operacion(fd_master);

        switch (op) {
            case READ: {
                char* payload = recibir_string(fd_conexion_master, query_control_logger);
                if (payload) {
                    // ## Lectura realizada: File <File:Tag>, contenido: <CONTENIDO>
                    log_info(query_control_logger, "## Lectura realizada: File <File:Tag>, contenido: %s", payload);
                    free(payload);
                } else {
                    log_error(query_control_logger, "Error recibiendo READ");
                }
                break;
            }
            case END: {
                log_info(query_control_logger, "## Query Finalizada - <END>");
                pthread_exit(NULL);
            }
            case WORKER_DOWN: {
                log_info(query_control_logger, "## Query Finalizada - <WORKER_DOWN>");
                pthread_exit(NULL);
                break;
            }
            case -1: {
                // Desconexión del Master
                log_info(query_control_logger, "Desconexión del Master %d", query->id);
                pthread_exit(NULL);
                break;
            }
            default:
                log_warning(query_control_logger, "Operación <%d> desconocida recibida del Master %d", op, query->id);
                pthread_exit(NULL);
                break;
        }
    }
    pthread_exit(NULL);
}