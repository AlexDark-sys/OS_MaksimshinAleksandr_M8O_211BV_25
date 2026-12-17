#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <errno.h>

#ifndef STEP
#define STEP 0
#endif

#define SIZE 4096

#define ERROR(msg) \
    ((void)write(STDERR_FILENO, msg "\n", sizeof(msg "\n") - 1))

#define CHECK(call) \
    do { \
        if ((call) == -1) { \
            ERROR(#call); \
            status = 1; \
        } \
    } while (0)

typedef struct {
    int n;
    char text[SIZE];
} Data;

int main(int argc, char **argv)
{
    if (argc != 5) {
        ERROR("Invalid arguments");
        return 1;
    }

    int fd = -1, status = 1, space = 0;

    Data *d = MAP_FAILED;

    sem_t *s[3] = {
        SEM_FAILED, SEM_FAILED, SEM_FAILED
    };

    fd = shm_open(argv[1], O_RDWR, 0);

    if (fd == -1) {
        ERROR("shm_open");
        goto cleanup;
    }

    d = mmap(NULL, sizeof(Data),
             PROT_READ | PROT_WRITE,
             MAP_SHARED, fd, 0);

    if (d == MAP_FAILED) {
        ERROR("mmap");
        goto cleanup;
    }

    for (int i = 0; i < 3; i++) {
        s[i] = sem_open(argv[i + 2], 0);

        if (s[i] == SEM_FAILED) {
            ERROR("sem_open");
            goto cleanup;
        }
    }

    if (sem_post(s[2]) == -1) {
        ERROR("sem_post");
        goto cleanup;
    }

    while (1) {
        if (sem_wait(s[STEP]) == -1) {
            if (errno == EINTR)
                continue;

            ERROR("sem_wait");
            goto cleanup;
        }

        int n = d->n;

        if (n < 0 || n > SIZE) {
            ERROR("Invalid data size");
            goto cleanup;
        }

        if (STEP == 0) {
            for (int i = 0; i < n; i++) {
                if (d->text[i] >= 'a' &&
                    d->text[i] <= 'z')
                    d->text[i] -= 'a' - 'A';
            }
        }
        else {
            int j = 0;

            for (int i = 0; i < n; i++) {
                char c = d->text[i];

                if (c != ' ' || !space)
                    d->text[j++] = c;

                space = (c == ' ');
            }

            d->n = j;
        }

        if (sem_post(s[STEP + 1]) == -1) {
            ERROR("sem_post");
            goto cleanup;
        }

        if (n == 0)
            break;
    }

    status = 0;

cleanup:

    for (int i = 0; i < 3; i++) {
        if (s[i] != SEM_FAILED)
            CHECK(sem_close(s[i]));
    }

    if (d != MAP_FAILED)
        CHECK(munmap(d, sizeof(Data)));

    if (fd != -1)
        CHECK(close(fd));

    return status;
}