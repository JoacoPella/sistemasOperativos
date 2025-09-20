#include "../include/gestor_colas.h"

t_lista* crear_cola() {
    t_lista* nueva_cola = malloc(sizeof(t_lista));
    nueva_cola->lista = list_create();
    pthread_mutex_init(&nueva_cola->mutex, NULL);
    return nueva_cola;
}

void agregar_cola(t_lista* cola, void* elemento) {
    pthread_mutex_lock(&cola->mutex);
    list_add(cola->lista, elemento);
    pthread_mutex_unlock(&cola->mutex);
}

void* pop_cola(t_lista* cola) {
    pthread_mutex_lock(&cola->mutex);
    void* elemento = NULL;
    if (!list_is_empty(cola->lista)) {
        elemento = list_remove(cola->lista, 0);
    }
    pthread_mutex_unlock(&cola->mutex);
    return elemento;
}

bool esta_vacia(t_lista* cola) {
    pthread_mutex_lock(&cola->mutex);
    bool vacia = list_is_empty(cola->lista);
    pthread_mutex_unlock(&cola->mutex);
    return vacia;
}

void destruir_cola(t_lista* cola) {
    list_destroy(cola->lista);
    pthread_mutex_destroy(&cola->mutex);
    free(cola);
}






