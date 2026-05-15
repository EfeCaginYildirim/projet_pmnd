
CC      = gcc
CFLAGS  = -Wall -Wextra -g -I..
LDFLAGS = -lcmocka -lm

SRC_DIR = ..
TEST_DIR = .

test_traitement: test_traitement.c $(SRC_DIR)/Traitement.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

WRAP_FLAGS = \
	-Wl,--wrap=open         \
	-Wl,--wrap=read         \
	-Wl,--wrap=write        \
	-Wl,--wrap=close        \
	-Wl,--wrap=tcgetattr    \
	-Wl,--wrap=tcsetattr    \
	-Wl,--wrap=cfsetispeed  \
	-Wl,--wrap=cfsetospeed

test_serie_linux: test_serie_linux.c $(SRC_DIR)/serie-linux.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(WRAP_FLAGS)


all: test_traitement test_serie_linux
	@echo ""
	@echo "══════════════════════════════════"
	@echo " Tests Traitement"
	@echo "══════════════════════════════════"
	./test_traitement
	@echo ""
	@echo "══════════════════════════════════"
	@echo " Tests Série Linux"
	@echo "══════════════════════════════════"
	./test_serie_linux

clean:
	rm -f test_traitement test_serie_linux