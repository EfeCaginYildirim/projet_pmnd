# Makefile — Tests unitaires CMocka pour le projet PMND
#
# Usage :
#   make          → génère model_for_test.c et compile l'exécutable
#   make test     → compile ET lance les tests
#   make clean    → supprime les fichiers générés

CC      = gcc
# -I.  : headers locaux   (model_test.h, stubs.h…)
# -I.. : headers du parent (port_detection.h, model.h…)
CFLAGS  = -Wall -Wextra -g -I. -I..
LDFLAGS = -lcmocka -lm

TARGET = test_pmnd

# Tous les .o sont locaux — plus de "../" dans OBJS
OBJS = test_pmnd.o      \
       model_for_test.o \
       stubs.o          \
       port_detection.o

.PHONY: all test clean

# make seul → compile seulement (sans exécuter)
all: $(TARGET)

# make test → compile ET lance les tests
test: $(TARGET)
	./$(TARGET)

# Édition de liens
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- Règles de compilation ---

# model_for_test.c est généré depuis ../model.c (remplacement d'include)
model_for_test.c: ../model.c
	sed 's/#include "model\.h"/#include "model_test.h"/' $< > $@

# model_for_test.o dépend explicitement du fichier généré ci-dessus
model_for_test.o: model_for_test.c
	$(CC) $(CFLAGS) -c -o $@ $<

# port_detection.o est compilé depuis le dossier parent
port_detection.o: ../port_detection.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Règle générique pour les autres sources locaux
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET) model_for_test.c