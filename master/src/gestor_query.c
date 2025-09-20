#include "../include/gestor_query.h"

// Definicion de variables globales 
int id_query_global = 0;
pthread_mutex_t mutex_id_query = PTHREAD_MUTEX_INITIALIZER;

t_lista* lista_querys = NULL;
t_lista* cola_ready = NULL; 

void inicializar_gestor_query(void) {
    id_query_global = 0; // Iniciar el ID global en 0
    pthread_mutex_init(&mutex_id_query, NULL);
    lista_querys = crear_lista(); // Crear la lista de queries
    cola_ready = crear_lista(); // Inicializar la cola de READY
}

void destruir_gestor_query(void) {
    if (cola_ready) {
        pthread_mutex_destroy(&cola_ready->mutex);
        list_destroy(cola_ready->lista); // Destruir la lista interna
        free(cola_ready);
        cola_ready = NULL;
    }
    destruir_lista_con_elementos(lista_querys, (void*)destruir_query);
    pthread_mutex_destroy(&mutex_id_query);
}

int obtener_nuevo_id() {
    pthread_mutex_lock(&mutex_id_query);
    int nuevo_id = id_query_global++;
    pthread_mutex_unlock(&mutex_id_query);
    return nuevo_id;
}

query_t* crear_query(char* path, int prioridad, int fd_query_control) {
    query_t* nueva_query = malloc(sizeof(query_t));
    nueva_query->id = obtener_nuevo_id();
    nueva_query->path = strdup(path);
    nueva_query->prioridad = prioridad;
    nueva_query->fd_query_control = fd_query_control;
    nueva_query->estado = READY;
    nueva_query->id_worker_asignado = -1;
    pthread_mutex_init(&nueva_query->mutex_interno, NULL);
    agregar_lista(lista_querys, nueva_query);
    agregar_lista(cola_ready, nueva_query);
    return nueva_query;
}

void destruir_query(query_t* query) {
    if (query) {
        free(query->path);
        pthread_mutex_destroy(&query->mutex_interno);
        free(query);
    }
}

void cambiar_estado_query(query_t* query, estado_query_t nuevo_estado) {
    pthread_mutex_lock(&query->mutex_interno);
    bool remover = (nuevo_estado == EXEC);
    query->estado = nuevo_estado;
    pthread_mutex_unlock(&query->mutex_interno);

    if (nuevo_estado == READY)
        agregar_lista(cola_ready, query);
    if (remover) // es decir que pasa a EXEC
        buscar_y_remover_query_por_id(cola_ready, query->id);
}

void asignar_worker_a_query(query_t* query, int id_worker) {
    if (query) {
        pthread_mutex_lock(&query->mutex_interno);
        query->id_worker_asignado = id_worker;
        query->estado = EXEC;
        pthread_mutex_unlock(&query->mutex_interno);
    }
}

query_t* buscar_query_ready() {
    // leer de las config se la planificacion e FIFO
    if (strcmp(algoritmo_planificacion, "FIFO") == 0) {
        return pop_lista(cola_ready);
    } else {
        // Implementar lógica para PRIORIDADES
        
    }
    return NULL;
}

// // buscar_query_por_id
query_t* buscar_y_remover_query_por_id(t_lista* querys, int id) {
    pthread_mutex_lock(&querys->mutex);
    for (int i = 0; i < querys->lista->elements_count; i++) {
        query_t* query = list_get(querys->lista, i);
        pthread_mutex_lock(&query->mutex_interno);
        if (query->id == id) {
            query_t* q = list_remove(querys->lista, i);
            pthread_mutex_unlock(&query->mutex_interno);
            pthread_mutex_unlock(&querys->mutex);
            return q;
        }
        pthread_mutex_unlock(&query->mutex_interno);
    }
    pthread_mutex_unlock(&querys->mutex);
    return NULL;
}