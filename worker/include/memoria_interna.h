#ifndef MEMORIA_INTERNA_H
#define MEMORIA_INTERNA_H

#include "gestor_worker.h"

void* espacio_memoria_principal;
t_marco* tabla_de_marcos;
t_dictionary* tabla_paginas_global;

//---------------------- INICIALIZACION/CREACION MEMORIA INTERNA ----------------------
void* inicializar_memoria_interna();
t_tabla_de_paginas* crear_tabla_paginas(char* file, char* tag, int cant_paginas);

//----------------------- LIBERACION/DESTRUCCION MEMORIA INTERNA -----------------------
void destruir_tabla_paginas(t_tabla_de_paginas* tabla);
void liberar_tabla_paginas_file_tag(char* file_tag_id);
void liberar_memoria_interna();
void liberar_marco(int nro_marco);

//----------------------- FUNCIONES DE MEMORIA INTERNA -----------------------
void aplicar_retardo_memoria();
int buscar_marco_libre();
void ocupar_marco(int nro_marco, t_tabla_de_paginas* tabla, int nro_pagina);
t_marco* obtener_marco_de_pagina(char* file_tag_id, int nro_pagina);
t_tabla_de_paginas* obtener_tabla_paginas(char* file, char* tag);
bool crear_file_tag_en_memoria(char* file, char* tag, int tamanio);

#endif 
#ifndef MEMORIA_INTERNA_H
#define MEMORIA_INTERNA_H

#include "gestor_worker.h"

extern void* espacio_memoria_principal;
extern t_marco* tabla_de_marcos;
extern t_dictionary* tabla_paginas_global;

//---------------------- INICIALIZACION/CREACION MEMORIA INTERNA ----------------------
void* inicializar_memoria_interna();
t_tabla_de_paginas* crear_tabla_paginas(char* file, char* tag, int cant_paginas);

//----------------------- LIBERACION/DESTRUCCION MEMORIA INTERNA -----------------------
void destruir_tabla_paginas(t_tabla_de_paginas* tabla);
void liberar_tabla_paginas_file_tag(char* file_tag_id);
void liberar_memoria_interna();
void liberar_marco(int nro_marco);

//----------------------- FUNCIONES DE MEMORIA INTERNA -----------------------
void aplicar_retardo_memoria();
int buscar_marco_libre();
void ocupar_marco(int nro_marco, t_tabla_de_paginas* tabla, int nro_pagina);
t_marco* obtener_marco_de_pagina(char* file_tag_id, int nro_pagina);
t_tabla_de_paginas* obtener_tabla_paginas(char* file, char* tag);
bool crear_file_tag_en_memoria(char* file, char* tag, int tamanio);

#endif 