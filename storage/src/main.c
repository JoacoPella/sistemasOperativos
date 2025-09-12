#include "../include/main.h"

int main(int argc, char* argv[]) {
    inicializar_storage();
    iniciar_servidor_storage();
    atender_conexiones_storage();
    terminar_programa();  
    return 0;
}
