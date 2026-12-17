#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <signal.h>
#include <errno.h>
#include <time.h>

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

void make_name(char *name, int index)
{
    char digits[32];
    const char prefix[] = "/lab3_";
    unsigned long pid = (unsigned long)getpid();

    int i = 0, j = 0;

    while (prefix[i]) {
        name[i] = prefix[i];
        i++;
    }

    do {
        digits[j++] = '0' + pid % 10;
        pid /= 10;
    } while (pid);

    while (j > 0)
        name[i++] = digits[--j];

    if (index >= 0) {
        name[i++] = '_';
        name[i++] = '0' + index;
    }

    name[i] = '\0';
}

int wait_done(sem_t *sem, pid_t pid[], int ending)
{
    while (1) {
        struct timespec ts;

        if (clock_gettime(CLOCK_REALTIME, &ts) == -1) {
            ERROR("clock_gettime");
            return -1;
        }

        ts.tv_sec++;

        if (sem_timedwait(sem, &ts) == 0)
            return 0;

        if (errno == EINTR)
            continue;

        if (errno != ETIMEDOUT) {
            ERROR("sem_timedwait");
            return -1;
        }

        for (int i = 0; i < 2; i++) {
            if (pid[i] <= 0)
                continue;

            int st;
            pid_t r = waitpid(pid[i], &st, WNOHANG);

            if (r == -1) {
                if (errno == EINTR)
                    continue;

                ERROR("waitpid");
                return -1;
            }

            if (r > 0) {
                pid[i] = -1;

                if (!ending || !WIFEXITED(st) ||
                    WEXITSTATUS(st) != 0) {
                    ERROR("Child process failed");
                    return -1;
                }
            }
        }
    }
}

int main(void)
{
    char name[64], semname[3][64];

    make_name(name, -1);

    for (int i = 0; i < 3; i++)
        make_name(semname[i], i);

    int fd = -1, status = 1;

    Data *d = MAP_FAILED;

    sem_t *s[3] = {
        SEM_FAILED, SEM_FAILED, SEM_FAILED
    };

    pid_t pid[2] = {-1, -1};

    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        ERROR("signal");
        goto cleanup;
    }

    fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);

    if (fd == -1) {
        ERROR("shm_open");
        goto cleanup;
    }

    if (ftruncate(fd, sizeof(Data)) == -1) {
        ERROR("ftruncate");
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
        s[i] = sem_open(semname[i],
                        O_CREAT | O_EXCL, 0600, 0);

        if (s[i] == SEM_FAILED) {
            ERROR("sem_open");
            goto cleanup;
        }
    }

    for (int i = 0; i < 2; i++) {
        pid[i] = fork();

        if (pid[i] == -1) {
            ERROR("fork");
            goto cleanup;
        }

        if (pid[i] == 0) {
            execl(i == 0 ? "./child1" : "./child2",
                  i == 0 ? "child1" : "child2",
                  name, semname[0], semname[1],
                  semname[2], (char *)NULL);

            ERROR("execl");
            _exit(1);
        }
    }

    for (int i = 0; i < 2; i++) {
        if (wait_done(s[2], pid, 0) == -1)
            goto cleanup;
    }

    while (1) {
        ssize_t n = read(STDIN_FILENO, d->text, SIZE);

        if (n == -1) {
            if (errno == EINTR)
                continue;

            ERROR("read");
            goto cleanup;
        }

        d->n = (int)n;

        if (sem_post(s[0]) == -1) {
            ERROR("sem_post");
            goto cleanup;
        }

        if (wait_done(s[2], pid, n == 0) == -1)
            goto cleanup;

        if (n == 0)
            break;

        int off = 0;

        while (off < d->n) {
            ssize_t w = write(STDOUT_FILENO,
                              d->text + off,
                              d->n - off);

            if (w == -1 && errno == EINTR)
                continue;

            if (w <= 0) {
                ERROR("write");
                goto cleanup;
            }

            off += (int)w;
        }
    }

    status = 0;

cleanup:

    if (status) {
        for (int i = 0; i < 2; i++) {
            if (pid[i] > 0) {
                if (kill(pid[i], SIGTERM) == -1 &&
                    errno != ESRCH)
                    ERROR("kill");
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        if (pid[i] <= 0)
            continue;

        int st;
        pid_t r;

        do {
            r = waitpid(pid[i], &st, 0);
        } while (r == -1 && errno == EINTR);

        if (r == -1 || !WIFEXITED(st) ||
            WEXITSTATUS(st) != 0) {
            ERROR("Child process failed");
            status = 1;
        }
    }

    for (int i = 0; i < 3; i++) {
        if (s[i] != SEM_FAILED) {
            CHECK(sem_close(s[i]));
            CHECK(sem_unlink(semname[i]));
        }
    }

    if (d != MAP_FAILED)
        CHECK(munmap(d, sizeof(Data)));

    if (fd != -1) {
        CHECK(close(fd));
        CHECK(shm_unlink(name));
    }

    return status;
}