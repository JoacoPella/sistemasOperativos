
#ifndef GESTOR_EJECUCION_H
#define GESTOR_EJECUCION_H

#include "gestor_query.h"
#include "gestor_worker.h"
#include "gestor_master.h"
#include "planificador.h"


void* gestionar_QueryControl_Worker(void* args);

#endif // GESTOR_EJECUCION_H