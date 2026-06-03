#include "Serie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

// =========================================================================
// ========================= VERSION WINDOWS ===============================
// =========================================================================
#if defined(_WIN32) || defined(_WIN64)

#include <windows.h>

static HANDLE hSerial; // Variable globale cachée dans ce fichier

int init_liaison_serie() {
    DCB dcbSerialParams = {0};
    COMMTIMEOUTS timeouts = {0};

    hSerial = CreateFile("COM3", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hSerial == INVALID_HANDLE_VALUE) {
        printf("Erreur ouverture COM3\n");
        return -1;
    }

    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);
    
    // Configuration à 500 000 Bauds pour s'aligner avec la STM32
    dcbSerialParams.BaudRate = 500000;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    timeouts.ReadIntervalTimeout = MAXDWORD; // Mode non-bloquant immédiat
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    SetCommTimeouts(hSerial, &timeouts);

    printf("Port COM3 ouvert à 500 000 bauds (Windows) !\n");
    return 0;
}

int lire_valeur_serie() {
    uint16_t sync_word = 0;
    uint16_t valeur_brute = 0;
    DWORD bytesRead;
    
    // Étape 1 : Recherche du Header de synchronisation 0xAAAA
    while (sync_word != 0xAAAA) {
        if (!ReadFile(hSerial, &sync_word, 2, &bytesRead, NULL) || bytesRead <= 0) {
            return -1;
        }
    }

    // Étape 2 : Lecture de la valeur sur 2 octets
    if (ReadFile(hSerial, &valeur_brute, 2, &bytesRead, NULL) && bytesRead == 2) {
        return (int)valeur_brute;
    }
    return -1;
}

void fermer_liaison_serie() {
    CloseHandle(hSerial);
}

void envoyer_commande_serie(char cmd) {
    DWORD bytesWritten;
    WriteFile(hSerial, &cmd, 1, &bytesWritten, NULL);
}

// =========================================================================
// ===================== VERSION LINUX / macOS =============================
// =========================================================================
#elif defined(__linux__) || defined(__APPLE__)

#include <fcntl.h>
#include <termios.h>
#include <dirent.h>
#include <math.h>

static int  fd_serial   = -1;  // L'équivalent du "HANDLE"
static int  fake_mode   = 0;   // 1 = mode DÉMO (pas de STM32, sinusoïde générée)
static long fake_count  = 0;   // compteur pour la sinusoïde

#ifdef __APPLE__
// Cherche /dev/tty.usbmodem* (nom variable selon le port USB)
static int trouver_port_mac(char *out, size_t sz) {
    DIR *d = opendir("/dev");
    if (!d) return -1;
    struct dirent *e;
    int found = -1;
    while ((e = readdir(d))) {
        if (strncmp(e->d_name, "tty.usbmodem", 12) == 0) {
            snprintf(out, sz, "/dev/%s", e->d_name);
            found = 0;
            break;
        }
    }
    closedir(d);
    return found;
}
#endif

int init_liaison_serie() {
    char port[64];
#ifdef __APPLE__
    if (trouver_port_mac(port, sizeof(port)) != 0)
        snprintf(port, sizeof(port), "/dev/tty.usbmodem"); 
#else
    snprintf(port, sizeof(port), "/dev/ttyACM0");
#endif

    fd_serial = open(port, O_RDWR | O_NOCTTY | O_SYNC);

    if (fd_serial < 0) {
        printf("Port serie indisponible (%s) — MODE DEMO active (sinusoide 50 Hz).\n", port);
        fake_mode = 1;
        return 0; // On bascule sur la génération virtuelle, le logiciel ne crash pas
    }

    struct termios tty;
    tcgetattr(fd_serial, &tty);

    // Configuration à 500 000 Bauds (vitesse cible du protocole binaire)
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
    printf("Port %s ouvert à 500 000 bauds !\n", port);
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
            if (read(fd_serial, &c1, 1) <= 0) return -1;
            if (c1 == 0xAA) {
                if (read(fd_serial, &c2, 1) <= 0) return -1;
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
            printf("%d \n",valeur_brute);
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
/*
int lire_valeur_serie() {
    // ==========================================
    // CAS 1 : MODE DÉMO (Carte débranchée)
    // ==========================================
    if (fake_mode) {
        double t = fake_count * 0.0001; 
        double v = 1.65 + 1.4 * sin(2.0 * M_PI * 50.0 * t); 
        int raw = (int)(v * 4095.0 / 3.3);
        
        if (raw < 0) raw = 0;
        if (raw > 4095) raw = 4095;
        
        fake_count++;
        usleep(100); // Petit délai pour laisser respirer l'affichage
        return raw; 
    }

    // ==========================================
    // CAS 2 : MODE RÉEL (Binaire brut sans Header)
    // ==========================================
    uint16_t valeur_brute = 0;

    // On pioche directement 2 octets du port série sans se poser de question
    if (read(fd_serial, &valeur_brute, 2) == 2) {
        return (int)valeur_brute; // Renvoie la valeur propre (0 à 4095)
    }
    
    return -1; // Rien sur le port série pour l'instant
}
*/
/*
int lire_valeur_serie() {
    if (fake_mode) {
        // ... (garde ton mode démo actuel)
    }

    uint8_t c1, c2;
    uint16_t valeur_brute = 0;
    
    // Étape 1 : Chasse au Header octet par octet pour être indestructible
    while (1) {
        if (read(fd_serial, &c1, 1) <= 0) return -1;
        if (c1 == 0xAA) {
            if (read(fd_serial, &c2, 1) <= 0) return -1;
            if (c2 == 0xAA) {
                break; // On a trouvé 0xAAAA ! On est parfaitement aligné !
            }
        }
    }

    // Étape 2 : On lit le nombre de 2 octets juste après
    if (read(fd_serial, &valeur_brute, 2) == 2) {
        return (int)valeur_brute;
    }
    
    return -1;
}
*/
/*
int lire_valeur_serie() {
    // SÉCURITÉ : Si la carte n'est pas branchée, on simule une sinusoïde propre
    if (fake_mode) {
        double t = fake_count * 0.0001; // Échantillonnage simulé à 10 kHz
        double v = 1.65 + 1.4 * sin(2.0 * M_PI * 50.0 * t); // Sinus 50 Hz centré à 1.65V
        int raw = (int)(v * 4095.0 / 3.3);
        if (raw < 0) raw = 0;
        if (raw > 4095) raw = 4095;
        fake_count++;
        return raw;
    }

    uint16_t sync_word = 0;
    uint16_t valeur_brute = 0;
    
    // Étape 1 : Recherche active du Header de synchronisation (0xAAAA)
    // On lit par paires d'octets jusqu'à trouver le début d'un paquet
    while (sync_word != 0xAAAA) {
        if (read(fd_serial, &sync_word, 2) <= 0) {
            return -1; // Rien à lire sur le port pour le moment
        }
    }

    // Étape 2 : On extrait l'échantillon binaire qui suit immédiatement (2 octets)
    if (read(fd_serial, &valeur_brute, 2) == 2) {
        return (int)valeur_brute; // Renvoie la valeur pure 12 bits de l'ADC
    }
    
    return -1;
}*/

#endif