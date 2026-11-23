#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <errno.h>
#include <string.h>

#ifndef STEP
#define STEP 0
#endif

#define SIZE 4096

typedef struct {
    int n;
    char text[SIZE];
} Data;

int main(int argc, char **argv)
{
    if (argc != 5)
        return 1;

    int fd = shm_open(argv[1], O_RDWR, 0);
    if (fd == -1) {
        perror("shm_open");
        return 1;
    }

    Data *d = mmap(NULL, sizeof(Data), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (d == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    sem_t *in = sem_open(argv[STEP + 2], 0);
    sem_t *out = sem_open(argv[STEP + 3], 0);
    if (in == SEM_FAILED || out == SEM_FAILED) {
        perror("sem_open");
        return 1;
    }

    int space = 0, ok = 1;

    while (1) {
        if (sem_wait(in) == -1) {
            if (errno == EINTR)
                continue;
            perror("sem_wait");
            ok = 0;
            break;
        }

        if (d->n == 0) {
            if (sem_post(out) == -1)
                ok = 0;
            break;
        }

        if (STEP == 0) {
            for (int i = 0; i < d->n; i++)
                if (d->text[i] >= 'a' && d->text[i] <= 'z')
                    d->text[i] -= 'a' - 'A';
        }
        else {
            int j = 0;
            for (int i = 0; i < d->n; i++) {
                char c = d->text[i];
                if (c != ' ' || !space)
                    d->text[j++] = c;
                space = (c == ' ');
            }
            d->n = j;
        }

        if (sem_post(out) == -1) {
            perror("sem_post");
            ok = 0;
            break;
        }
    }

    sem_close(in);
    sem_close(out);
    munmap(d, sizeof(Data));
    close(fd);
    return !ok;
}