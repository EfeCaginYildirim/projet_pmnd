#include "Serie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    dcbSerialParams.BaudRate = CBR_115200;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50; // On réduit le timeout pour que ça aille vite !
    timeouts.ReadTotalTimeoutMultiplier = 10;
    SetCommTimeouts(hSerial, &timeouts);

    printf("Port COM3 ouvert (Windows) !\n");
    return 0;
}

int lire_valeur_serie() {
    char bufferSW[100];
    DWORD bytesRead;
    
    if (ReadFile(hSerial, bufferSW, sizeof(bufferSW) - 1, &bytesRead, NULL)) {
        if (bytesRead > 0) {
            bufferSW[bytesRead] = '\0';
            return atoi(bufferSW); // Convertit le texte en entier
        }
    }
    return -1; // Code d'erreur si rien n'est lu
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
#include <unistd.h>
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
        snprintf(port, sizeof(port), "/dev/tty.usbmodem"); // n'existera pas → bascule en mode démo
#else
    snprintf(port, sizeof(port), "/dev/ttyACM0");
#endif

    fd_serial = open(port, O_RDWR | O_NOCTTY | O_SYNC);

    if (fd_serial < 0) {
        printf("Port serie indisponible (%s) — MODE DEMO active (sinusoide 50 Hz).\n", port);
        fake_mode = 1;
        return 0; // on continue en mode démo, l'UI s'ouvre quand même
    }

    struct termios tty;
    tcgetattr(fd_serial, &tty);

    // Configuration 115200 Bauds, 8 bits, 1 stop, pas de parité
    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);
    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
    tty.c_iflag &= ~IGNBRK;
    tty.c_lflag = 0;
    tty.c_oflag = 0;
    tty.c_cc[VMIN]  = 0;
    tty.c_cc[VTIME] = 1; // Timeout de 0.1 seconde
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~(PARENB | PARODD);
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CRTSCTS;

    tcsetattr(fd_serial, TCSANOW, &tty);
    printf("Port %s ouvert !\n", port);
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
        // Sinusoide 50 Hz, centree a 1.65V, amplitude 1.4V, echantillonnage ~1 kHz
        double t = fake_count * 0.001;
        double v = 1.65 + 1.4 * sin(2.0 * M_PI * 50.0 * t);
        int raw = (int)(v * 4095.0 / 3.3);
        if (raw < 0) raw = 0;
        if (raw > 4095) raw = 4095;
        fake_count++;
        usleep(1000); // ~1 kHz
        return raw;
    }

    char buffer[32];
    int i = 0;
    char c;

    // On lit 1 par 1 jusqu'à trouver la fin de la ligne ('\n')
    while (read(fd_serial, &c, 1) > 0) {
        if (c == '\n') break;           // Fin du mot !
        if (c != '\r' && i < 31) {      // On ignore les retours chariot
            buffer[i] = c;
            i++;
        }
    }

    // Si on a bien lu un truc, on le convertit en nombre
    if (i > 0) {
        buffer[i] = '\0'; // On ferme la chaîne de caractères
        return atoi(buffer);
    }

    return -1; // Rien reçu
}

#endif
