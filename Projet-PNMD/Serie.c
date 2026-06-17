/**
 * @file Serie.c
 * @brief Implémentation de la gestion de la communication série (Windows et Linux/macOS).
 * @author enzoa
 * @date 31/03/2026
 */

#include "Serie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

// =========================================================================
// ========================= VERSION WINDOWS ===============================
// =========================================================================
#if defined(_WIN32) || defined(_WIN64)

#include <windows.h>

static HANDLE hSerial = INVALID_HANDLE_VALUE; // Variable globale cachée dans ce fichier
static int  fake_mode   = 0;
static long fake_count  = 0;

int init_liaison_serie(const char * port) {
    char win_port[64];
    snprintf(win_port, sizeof(win_port), "\\\\.\\%s", port);

    hSerial = CreateFile(win_port, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);

    if (hSerial == INVALID_HANDLE_VALUE) {
        printf("Port serie indisponible (%s) — MODE DEMO active (sinusoide 50 Hz).\n", port);
        fake_mode = 1;
        return 0; 
    }

    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);

    dcbSerialParams.BaudRate = 1000000;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    SetCommTimeouts(hSerial, &timeouts);

    printf("Port %s ouvert a 1 000 000 bauds !\n", port);
    return 0;
}

void fermer_liaison_serie() {
    if (!fake_mode && hSerial != INVALID_HANDLE_VALUE) CloseHandle(hSerial);
}

void envoyer_commande_serie(char cmd) {
    if (fake_mode) return;
    DWORD bytesWritten;
    WriteFile(hSerial, &cmd, 1, &bytesWritten, NULL);
}

int lire_valeur_serie() {
    if (fake_mode) {
        double t = fake_count * 0.0001; 
        double v = 1.65 + 1.4 * sin(2.0 * M_PI * 50.0 * t) * sin(2.0 * M_PI * 0.1 * t);  
        int raw = (int)(v * 4095.0 / 3.3);
        
        if (raw < 0) raw = 0;
        if (raw > 4095) raw = 4095;
        
        fake_count++;
        Sleep(0); // Equivalent de usleep sous Windows
        return raw;
    }

    static int echantillons_restants = 0;
    uint16_t valeur_brute = 0;
    DWORD bytesRead;

    if (echantillons_restants == 0) {
        uint8_t c1 = 0, c2 = 0;
        while (1) {
            ReadFile(hSerial, &c1, 1, &bytesRead, NULL);
            if (bytesRead == 0) return -1;
            if (c1 == 0xAA) {
                ReadFile(hSerial, &c2, 1, &bytesRead, NULL);
                if (bytesRead == 0) return -1;
                if (c2 == 0xAA) {
                    echantillons_restants = 50; 
                    break;
                }
            }
        }
    }

    if (echantillons_restants > 0) {
        ReadFile(hSerial, &valeur_brute, 2, &bytesRead, NULL);
        if (bytesRead == 2) {
            echantillons_restants--;
            return (int)valeur_brute; 
        }
        else if (bytesRead > 0) {
            echantillons_restants = 0;
            return -1;
        }
    }
    return -1;
}

// =========================================================================
// ===================== VERSION LINUX / macOS =============================
// =========================================================================
#elif defined(__linux__) || defined(__APPLE__)

#include <fcntl.h>
#include <termios.h>
#include <dirent.h>
#include <unistd.h>

static int  fd_serial   = -1;  // L'équivalent du "HANDLE"
static int  fake_mode   = 0;   // 1 = mode DÉMO (pas de STM32, sinusoïde générée)
static long fake_count  = 0;   // compteur pour la sinusoïde

int init_liaison_serie(const char * port) {
    fd_serial = open(port, O_RDWR | O_NOCTTY | O_SYNC);

    if (fd_serial < 0) {
        printf("Port serie indisponible (%s) — MODE DEMO active (sinusoide 50 Hz).\n", port);
        fake_mode = 1;
        return 0; // On bascule sur la génération virtuelle, le logiciel ne crash pas
    }

    struct termios tty;
    tcgetattr(fd_serial, &tty);

    // Configuration à 1 000 000 Bauds (vitesse cible du protocole binaire)
#ifndef B1000000
#define B1000000 1000000
#endif
    cfsetospeed(&tty, B1000000);
    cfsetispeed(&tty, B1000000);
    
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN]  = 1;   // Attend au moins 1 octet pour ne pas tourner dans le vide
    tty.c_cc[VTIME] = 0;   
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    tcsetattr(fd_serial, TCSANOW, &tty);
    printf("Port %s ouvert à 1 000 000 bauds !\n", port);
    return 0;
}

void fermer_liaison_serie() {
    if (!fake_mode && fd_serial >= 0) close(fd_serial);
}

void envoyer_commande_serie(char cmd) {
    if (fake_mode) return;
    write(fd_serial, &cmd, 1);
}

int lire_valeur_serie() {
    if (fake_mode) {
        double t = fake_count * 0.0001; 
        double v = 1.65 + 1.4 * sin(2.0 * M_PI * 50.0 * t) * sin(2.0 * M_PI * 0.1 * t);  
        int raw = (int)(v * 4095.0 / 3.3);
        
        if (raw < 0) raw = 0;
        if (raw > 4095) raw = 4095;
        
        fake_count++;
        usleep(100); 
        return raw;
    }

    static int echantillons_restants = 0;
    uint16_t valeur_brute = 0;

    // Étape 1 : Recherche du Header 0xAAAA si on commence un nouveau paquet
    if (echantillons_restants == 0) {
        uint8_t c1 = 0, c2 = 0;
        while (1) {
            if (read(fd_serial, &c1, 1) <= 0) 
                return -1;
            if (c1 == 0xAA) {
                if (read(fd_serial, &c2, 1) <= 0) 
                    return -1;
                if (c2 == 0xAA) {
                    echantillons_restants = 50; // Aligné ! 50 points attendus
                    break;
                }
            }
        }
    }

    // Étape 2 : Lecture des données à l'intérieur du paquet
    if (echantillons_restants > 0) {
        int n = read(fd_serial, &valeur_brute, 2);
        if (n == 2) {
            echantillons_restants--;
            //==== Décommentez la ligne dessous pour afficher les valeurs brutes dans le terminal : peut être utile pour débugger ======
            //printf("%d \n",valeur_brute);
            return (int)valeur_brute; // Succès !
        }
        else if (n > 0) {
            // Cas rare : on a lu 1 seul octet au lieu de 2 (donnée corrompue/coupée)
            // Là oui, on a perdu l'alignement, on force la re-synchronisation
            echantillons_restants = 0;
            return -1;
        }
    }

    // Si n <= 0, le buffer est juste temporairement vide, 
    // on quitte SANS remettre echantillons_restants à 0.
    return -1;
}

#endif