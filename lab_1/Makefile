CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic

TARGETS = main child1 child2

all: $(TARGETS)

main: main.c
	$(CC) $(CFLAGS) -o main main.c

child1: child1.c
	$(CC) $(CFLAGS) -o child1 child1.c

child2: child2.c
	$(CC) $(CFLAGS) -o child2 child2.c

clean:
	rm -f $(TARGETS) trace.log

run: all
	./main

.PHONY: all clean run