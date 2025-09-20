#ifndef PLANNER_H_
#define PLANNER_H_

#include "gestor_master.h"

//===========================
//==== HEADERS FUNCIONES ====
//===========================
void* atender_worker(void* arg);
void asignar_query_a_worker(int query_id, char* relative_path, int pc);

#endif