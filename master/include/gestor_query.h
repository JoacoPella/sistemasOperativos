#ifndef GESTOR_QUERY_H
#define GESTOR_QUERY_H

#include "gestor_master.h"
#include "gestor_colas.h"


int obtener_nuevo_id(); // Prototipo para la función que genera IDs únicos
void inicializar_gestor_query();
query_t* iniciarQuery(char* path, int prioridad, int fd_query_control);
void destruirQuery(query_t* query);
void cambiarEstadoQuery(query_t* query, estado_query_t nuevo_estado);
void asignarWorkerAQuery(query_t* query, int id_worker);
void destruir_gestor_query();
#endif // GESTOR_QUERY_H