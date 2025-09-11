#include "../include/main.h"

int main(int argc, char* argv[]) {

    inicializar_master();
    iniciar_servidor_master();
    atender_conexiones_master();
    terminar_programa();

    return 0;
}
