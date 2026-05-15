#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <string.h>
// Ce code represente la version xompatible linux du code serie.c qui lui etait compatible windows uniquement, on l'utilisera si on choisit linux
int df = -1 ; // sortie lu

int init_liaison_serie(){
    // 🔌 Ouvrir le port série (adapter si besoin)
    df = open("/dev/ttyUSB0", O_RDWR | O_NOCTTY | O_NDELAY);

    if (df == -1) {
        perror("Erreur ouverture port serie");
        return 1;
    }
    //configuration port

      struct termios options; //configuration du port
    tcgetattr(df, &options); // configuration actuel du port

    cfsetispeed(&options, B115200); //definition du baudrate de la liaison
    cfsetospeed(&options, B115200);

    //definition du format des donnee
    options.c_cflag &= ~PARENB;  // pas de bit de parite (pas necessair dans notre cas)
    options.c_cflag &= ~CSTOPB;  //masque pour le champs des bit
    options.c_cflag &= ~CSIZE;  //taille predefinit 8 bit
    options.c_cflag |= CS8 | CREAD | CLOCAL; //permet le flux direct sans traitement

    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_iflag &= ~(IXON | IXOFF | IXANY);  //pas de post traitement 
    options.c_oflag &= ~OPOST; 

    // ⏱️ timeout
    options.c_cc[VMIN]  = 0; //minimum de caractere
    options.c_cc[VTIME] = 5; // temps d'attente max 

    tcsetattr(df, TCSANOW, &options);  //application des changement

    return 0;
}
int lecture_liaison_serie() {
    if(df ==-1){
        perror("Erreur ouverture port serie");
        return 1;
    }
   

    char buffer_lecture[100];
    memset(buffer_lecture, 0, sizeof(buffer_lecture));

    // 📥 Lecture
    int bytesRead = read(df, buffer_lecture, sizeof(buffer_lecture) - 1);

    if (bytesRead > 0) {
        buffer_lecture[bytesRead] = '\0';
        // printf("Recu: %d\n", atoi(buffer));
    }

    // 📤 Envoi (équivalent WriteFile)
    char msg[] = "c";
    write(df, msg, strlen(msg));

    

    return atoi(buffer_lecture);
}

int close_serie(){
    df=-1 ;
    close(df);
}