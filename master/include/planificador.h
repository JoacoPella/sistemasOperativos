#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

#include "gestor_master.h"
#include "gestor_query.h"
#include "gestor_worker.h"
#include "gestor_ejecucion.h"

void iniciar_planificador();
void detener_planificador();

datos_ejecucion_t* crear_datos_para_ejecucion(query_t* query, worker_t* worker, sem_t* sem_replanificar);
#endif  