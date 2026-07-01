CC = gcc
CFLAGS = -Wall -Wextra -std=c11

all: simulador

simulador: simulador.c fila.c fila.h processo.h
	$(CC) $(CFLAGS) -o simulador simulador.c fila.c

clean:
	rm -f simulador

.PHONY: all clean
