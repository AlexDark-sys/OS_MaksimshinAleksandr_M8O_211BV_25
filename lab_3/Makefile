CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic

all: main child1 child2

main: main.c
	$(CC) $(CFLAGS) main.c -o main -pthread

child1: child.c
	$(CC) $(CFLAGS) -DSTEP=0 child.c -o child1 -pthread

child2: child.c
	$(CC) $(CFLAGS) -DSTEP=1 child.c -o child2 -pthread

run: all
	./main

clean:
	rm -f main child1 child2

.PHONY: all run clean