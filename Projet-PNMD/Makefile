# ==========================================
# MAKEFILE UNIVERSEL (Threads + SDL2 + Serie)
# ==========================================

CC = gcc

# Options de compilation 
# 'sdl2-config' trouve automatiquement où est installée la SDL sur le PC
CFLAGS = -Wall -Wextra $(shell sdl2-config --cflags)

# Bibliothèques à lier : Threads, SDL2, SDL_ttf (texte) et Maths (-lm)
LDFLAGS = -lpthread $(shell sdl2-config --libs) -lSDL2_ttf -lm

# La liste de TOUS nos fichiers sources
# (Assure-toi d'avoir bien renommé ton fichier en main.c)
SRCS = stm32_PC_gestion_v1.c Serie.c Traitement.c display-2.c
OBJS = $(SRCS:.c=.o)
TARGET = oscillo

# Règle principale
all: $(TARGET)

# Comment fabriquer l'exécutable
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Comment compiler chaque petit fichier .c en .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Nettoyer le dossier
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean