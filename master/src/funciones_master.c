#include "../include/funciones_master.h"

// ===========================================
// =========== FUNCIONES PARA INSTANCIAS =====
// ===========================================
t_query* crear_query_test(int id, char* path, int pc) {
    t_query* query = malloc(sizeof(query));
    query->id = id;
    query->relative_path = strdup(path);
    query->pc = pc;
    return query;
}
