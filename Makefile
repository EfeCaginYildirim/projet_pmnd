CC     = gcc
TARGET = mesure_app
SRC    = main.c

GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS   = $(shell pkg-config --libs   gtk+-3.0)

CFLAGS = -Wall -Wextra -g -static-libgcc $(GTK_CFLAGS)
LIBS   = $(GTK_LIBS) -pthread

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
