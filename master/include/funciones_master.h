#ifndef FUNCIONES_MASTER_H_
#define FUNCIONES_MASTER_H_

#include "gestor_master.h"


//=====================
//==== ESTRUCTURAS ====
//=====================

// Estructura para una Query
typedef struct {
    int id;
    char* relative_path;
    int pc;
    int prioridad; 
} t_query;

// Estructura para un Worker
typedef struct {
    char* id;
    int fd_cliente;
    bool habilitado;
    bool esta_libre;
    void* query_actual; // Usamos void* para flexibilidad, o t_query* si lo preferís
    sem_t sem_asignacion;
} t_worker;

//===========================
//==== HEADERS FUNCIONES ====
//===========================
t_query* crear_query_test(int id, char* path, int pc);

#endif