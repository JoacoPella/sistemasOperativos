#ifndef GESTOR_COLAS_H
#define GESTOR_COLAS_H

#include "gestor_master.h"

struct t_lista{
    t_list* lista;
    pthread_mutex_t mutex;
};

t_lista* crear_cola();
void agregar_cola(t_lista* cola, void* elemento);
void* pop_cola(t_lista* cola);
bool esta_vacia(t_lista* cola);
void destruir_cola(t_lista* cola);


#endif