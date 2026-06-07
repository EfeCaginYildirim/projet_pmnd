/**
 * @file port_detection.c
 * @brief Implémentation de la détection automatique du port série.
 */

#include "port_detection.h"
#include <stdio.h>
#include <string.h>

// ====    GESTION DE LA COMPATIBILITÉ WINDOWS / LINUX    ====
#ifdef _WIN32
    #include <io.h>
    #define F_OK 0
    #define VERIFIER_PORT(p) (_access(p, F_OK) == 0)
#else
    #include <unistd.h>
    #define VERIFIER_PORT(p) (access(p, F_OK) == 0)
#endif

char* detecter_port_auto(void) {
    #ifdef _WIN32
        char* ports_communs[] = {"COM3", "COM4", "COM5", "COM6"};
    #else
        // Ports standards pour la Nucleo sous Linux / Mac
        char* ports_communs[] = {"/dev/ttyACM0", "/dev/ttyACM1", "/dev/ttyUSB0", "/dev/ttyUSB1"};
    #endif
    
    int nb_ports = sizeof(ports_communs) / sizeof(ports_communs[0]);

    for (int i = 0; i < nb_ports; i++) {
        if (VERIFIER_PORT(ports_communs[i])) {
            return ports_communs[i]; // Port trouvé !
        }
    }
    return NULL; // Aucun port n'a répondu
}