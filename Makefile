CC = gcc
CFLAGS = -Wall -Wextra -g

inventory: main.o inventory.o
	$(CC) $(CFLAGS) main.o inventory.o -o inventory

main.o: main.c inventory.h
	$(CC) $(CFLAGS) -c main.c

inventory.o: inventory.c inventory.h
	$(CC) $(CFLAGS) -c inventory.c

.PHONY: clean
clean:
	rm -f inventory main.o inventory.o
