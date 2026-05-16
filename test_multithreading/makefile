# Compilateur C standard
CC = gcc

# Flags pour afficher les warnings (toujours utile pour le debug)
CFLAGS = -Wall -Wextra

# Edition de liens : indispensable pour le multithreading
LDFLAGS = -lpthread

# Fichiers du projet (à mettre à jour si j'ajoute des trucs plus tard)
SRC = stm32_PC_gestion_v0.c
EXEC = test_moteur

# Cible par défaut quand je tape juste "make"
all: $(EXEC)

# Règle de compilation de l'exécutable
$(EXEC): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(EXEC) $(LDFLAGS)


clean:
	rm -f $(EXEC)