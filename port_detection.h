/**
 * @file port_detection.h
 * @brief Détection automatique du port série (COM sur Windows, /dev/tty sur Linux/macOS).
 */

#ifndef PORT_DETECTION_H
#define PORT_DETECTION_H

/**
 * @brief Détecte automatiquement le port série utilisé par l'oscilloscope.
 * @return Une chaîne de caractères contenant le nom du port détecté, 
 *         ou NULL si aucun port correspondant n'est trouvé.
 */
char* detecter_port_auto(void);

#endif // PORT_DETECTION_H