//
// Created by enzoa on 31/03/2026.
//
/*
include <windows.h>
#include <stdio.h>
#include "Serie.h"
#include <stdlib.h>

int liaison_serie() {
    HANDLE hSerial;
    DCB dcbSerialParams = {0};
    COMMTIMEOUTS timeouts = {0};

    // 🔌 Ouvrir le port COM3
    hSerial = CreateFile("COM3",
                         GENERIC_READ | GENERIC_WRITE,
                         0,
                         NULL,
                         OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL,
                         NULL);

    if (hSerial == INVALID_HANDLE_VALUE) {
        printf("Erreur ouverture port\n");
        return 1;
    }

    // ⚙️ Configuration UART
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    if (!GetCommState(hSerial, &dcbSerialParams)) {
        printf("Erreur GetCommState\n");
        CloseHandle(hSerial);
        return 1;
    }

    dcbSerialParams.BaudRate = CBR_115200;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;

    if (!SetCommState(hSerial, &dcbSerialParams)) {
        printf("Erreur SetCommState\n");
        CloseHandle(hSerial);
        return 1;
    }

    // ⏱️ Configuration des timeouts
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 500;   // 0.5 seconde
    timeouts.ReadTotalTimeoutMultiplier = 10;

    timeouts.WriteTotalTimeoutConstant = 500;
    timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(hSerial, &timeouts)) {
        printf("Erreur SetCommTimeouts\n");
        CloseHandle(hSerial);
        return 1;
    }

    //printf("Port ouvert. Lecture en cours...\n");

    char buffer[100];
    DWORD bytesRead;
    DWORD bytesWritten;

    // 🔄 Boucle principale


        // 📥 Lire
        if (ReadFile(hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
            if (bytesRead > 0) {
                buffer[bytesRead] = '\0';
              //printf("Recu: %d\n", atoi(buffer));
            }
        }

        // 📤 Exemple d'envoi (optionnel)
        char msg[] = "c";
        WriteFile(hSerial, msg, sizeof(msg) - 1, &bytesWritten, NULL);

        // pause 1 seconde


    CloseHandle(hSerial);
    return atoi(buffer);

}
*/