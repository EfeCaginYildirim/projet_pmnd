# Makefile - macOS build (SDL2 + SDL2_ttf via Homebrew)

CC = cc
CFLAGS = -std=c99 -Wall $(shell sdl2-config --cflags) -I/opt/homebrew/include
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_ttf -lm

SRCS = main.c display-2.c serie-linux.c Traitement.c
OBJS = $(SRCS:.c=.o)
TARGET = untitled3

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
