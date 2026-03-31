#include <gtk/gtk.h>
#include <windows.h>

static void envoyer_lettre_c(GtkWidget *widget, gpointer data) {
    HANDLE hSerial = (HANDLE)data;
    char cmd = 'c';
    DWORD bytesWritten;
    DWORD bytesRead;
    char buffer[100];

    if (hSerial != INVALID_HANDLE_VALUE) {
        if (!WriteFile(hSerial, &cmd, 1, &bytesWritten, NULL)) {
            g_printerr("Erreur ecriture\n");
        } else {
            g_print("Lettre 'C' envoyee\n");
        }
    }
    if(ReadFile(hSerial, buffer, sizeof(buffer)-1, &bytesRead, NULL)){
        if(bytesRead>0){
            buffer[bytesRead]='\0';
            printf("Recu: %s\n", buffer);
            printf("BytesRead= %d\n", bytesRead);
        }
    }
}

int main(int argc, char *argv[]) {
    GtkWidget *window, *button;
    HANDLE hSerial;

    hSerial = CreateFile("COM5", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (hSerial == INVALID_HANDLE_VALUE) {
        g_printerr("Probleme d'ouverture de COM.\n");
        return 1;
    }

    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);
    dcbSerialParams.BaudRate = CBR_115200;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    gtk_init(&argc, &argv);

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "STM32 Control");
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    button = gtk_button_new_with_label("Envoyer 'C'");
    g_signal_connect(button, "clicked", G_CALLBACK(envoyer_lettre_c), (gpointer)hSerial);

    gtk_container_add(GTK_CONTAINER(window), button);
    gtk_widget_show_all(window);

    gtk_main();

    CloseHandle(hSerial);
    return 0;
}