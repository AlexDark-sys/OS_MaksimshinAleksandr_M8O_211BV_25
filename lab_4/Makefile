CC = gcc
CFLAGS = -std=c99 -Wall -Wextra

all: lib1.so lib2.so main1 main2

lib1.so: lib1.c head.h
	$(CC) $(CFLAGS) -fPIC -shared lib1.c -o lib1.so -lm

lib2.so: lib2.c head.h
	$(CC) $(CFLAGS) -fPIC -shared lib2.c -o lib2.so -lm

main1: main1.c functions.c head.h lib1.so
	$(CC) $(CFLAGS) main1.c functions.c -L. -l1 -Wl,-rpath,'$$ORIGIN' -o main1 -lm

main2: main2.c functions.c loader.c head.h
	$(CC) $(CFLAGS) main2.c functions.c loader.c -o main2 -ldl -lm

run: all
	./main2

clean:
	rm -f main1 main2 lib1.so lib2.so

.PHONY: all run clean