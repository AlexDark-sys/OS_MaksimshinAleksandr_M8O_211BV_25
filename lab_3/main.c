#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <errno.h>

#define SIZE 4096

typedef struct {
    int n;
    char text[SIZE];
} Data;

int main(void)
{
    char name[64], semname[3][64];

    snprintf(name, sizeof(name), "/lab3_%ld", (long)getpid());
    for (int i = 0; i < 3; i++)
        snprintf(semname[i], sizeof(semname[i]), "/lab3_%ld_%d", (long)getpid(), i);

    int fd = -1, status = 1, started = 0;
    Data *d = MAP_FAILED;
    sem_t *s[3] = { SEM_FAILED, SEM_FAILED, SEM_FAILED };
    pid_t pid[2] = { -1, -1 };

    fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd == -1 || ftruncate(fd, sizeof(Data)) == -1)
        goto cleanup;

    d = mmap(NULL, sizeof(Data), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (d == MAP_FAILED)
        goto cleanup;

    for (int i = 0; i < 3; i++) {
        s[i] = sem_open(semname[i], O_CREAT | O_EXCL, 0600, 0);
        if (s[i] == SEM_FAILED)
            goto cleanup;
    }

    for (int i = 0; i < 2; i++) {
        pid[i] = fork();
        if (pid[i] == -1)
            goto cleanup;

        if (pid[i] == 0) {
            char index[2];
            snprintf(index, sizeof(index), "%d", i);
            execl(i == 0 ? "./child1" : "./child2",
                  i == 0 ? "child1" : "child2",
                  name, semname[0], semname[1], semname[2], (char *)NULL);
            perror("exec");
            _exit(1);
        }
        started++;
    }

    status = 0;

    while (1) {
        ssize_t n = read(STDIN_FILENO, d->text, SIZE);

        if (n < 0 && errno == EINTR)
            continue;

        if (n < 0) {
            perror("read");
            status = 1;
            n = 0;
        }

        d->n = (int)n;

        if (sem_post(s[0]) == -1) {
            status = 1;
            break;
        }

        while (sem_wait(s[2]) == -1 && errno == EINTR) {
        }

        if (n <= 0)
            break;

        int off = 0;
        while (off < d->n) {
            ssize_t w = write(STDOUT_FILENO, d->text + off, (size_t)(d->n - off));

            if (w < 0 && errno == EINTR)
                continue;

            if (w <= 0) {
                status = 1;
                break;
            }

            off += (int)w;
        }

        if (status)
            break;
    }

cleanup:
    if (status)
        perror("lab3");

    if (status && started) {
        for (int i = 0; i < started; i++)
            kill(pid[i], SIGTERM);
    }

    for (int i = 0; i < started; i++) {
        int st;
        if (waitpid(pid[i], &st, 0) == -1 || !WIFEXITED(st) || WEXITSTATUS(st) != 0)
            status = 1;
    }

    for (int i = 0; i < 3; i++) {
        if (s[i] != SEM_FAILED)
            sem_close(s[i]);
        sem_unlink(semname[i]);
    }

    if (d != MAP_FAILED)
        munmap(d, sizeof(Data));

    if (fd != -1)
        close(fd);

    shm_unlink(name);

    return status;
}