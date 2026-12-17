#include "dag.h"
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>

static void logline(int fd, const char *event, const char *id)
{
    write(fd, event, strlen(event));
    write(fd, id, strlen(id));
    write(fd, "\n", 1);
}

static int launch(Job *j)
{
    pid_t p = fork();
    if (!p) {
        if (setpgid(0, 0) < 0) _exit(126);
        execl("/bin/sh", "sh", "-c", j->command, (char *)NULL);
        _exit(127);
    }
    if (p < 0) return -1;

    j->pid = p;
    if (setpgid(p, p) < 0 && errno != EACCES) return -1;

    logline(1, "START ", j->id);
    return 0;
}

static void cancel(Graph *g)
{
    for (int i = 0; i < g->n; i++) {
        pid_t p = g->jobs[i].pid;
        if (p > 0) {
            kill(-p, SIGKILL);
            kill(p, SIGKILL);
        }
    }
    while (waitpid(-1, NULL, 0) > 0 || errno == EINTR) {
    }
}

static int schedule(Graph *g, pthread_mutex_t *locks)
{
    int running = 0, done = 0;

    while (done < g->n) {
        int status;
        pid_t p = waitpid(-1, &status, WNOHANG);

        if (p < 0 && errno == EINTR) continue;
        if (p < 0 && (running || errno != ECHILD)) return 1;

        if (p <= 0) {
            int started = 0;

            for (int i = 0; i < g->n && running < g->limit; i++) {
                Job *j = &g->jobs[i];

                if (j->pid || j->left) continue;

                if (j->lock >= 0) {
                    int rc = pthread_mutex_trylock(&locks[j->lock]);
                    if (rc == EBUSY) continue;
                    if (rc) return 1;
                }

                if (launch(j) < 0) {
                    if (!j->pid && j->lock >= 0)
                        pthread_mutex_unlock(&locks[j->lock]);
                    return 1;
                }

                running++;
                started = 1;
                break;
            }

            if (started) continue;
            if (!running) return 1;

            p = waitpid(-1, &status, 0);
            if (p < 0 && errno == EINTR) continue;
            if (p < 0) return 1;
        }

        int i = 0;
        while (i < g->n && g->jobs[i].pid != p) i++;
        if (i == g->n) continue;

        Job *j = &g->jobs[i];

        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            logline(2, "FAIL ", j->id);
            return 1;
        }

        logline(1, "DONE ", j->id);

        if (j->lock >= 0)
            pthread_mutex_unlock(&locks[j->lock]);

        j->pid = -1;
        running--;
        done++;

        for (int v = 0; v < g->n; v++)
            if (g->edge[i][v]) g->jobs[v].left--;
    }

    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        logline(2, "Usage: ./dag ", "file.yaml");
        return 2;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        logline(2, "Cannot open ", argv[1]);
        return 2;
    }

    char data[65537];
    size_t size = 0;

    while (size < sizeof data) {
        ssize_t r = read(fd, data + size, sizeof data - size);

        if (r < 0 && errno == EINTR) continue;
        if (r < 0) {
            close(fd);
            return 2;
        }
        if (!r) break;

        size += r;
    }
    close(fd);

    if (size == sizeof data || memchr(data, 0, size)) {
        logline(2, "Invalid file or size > ", "64 KiB");
        return 2;
    }

    data[size] = 0;

    Graph g = { 0 };
    const char *error = parse(&g, data);
    if (!error) error = validate(&g);

    if (error) {
        logline(2, "ERROR ", error);
        return 2;
    }

    if (prctl(PR_SET_CHILD_SUBREAPER, 1, 0, 0, 0) < 0)
        return 1;

    pthread_mutex_t locks[MAX];
    int initialized = 0;

    for (; initialized < g.locks; initialized++)
        if (pthread_mutex_init(&locks[initialized], NULL)) break;

    int failed = initialized != g.locks || schedule(&g, locks);

    if (failed) {
        cancel(&g);

        for (int i = 0; i < g.n; i++) {
            Job *j = &g.jobs[i];
            if (j->pid > 0 && j->lock >= 0)
                pthread_mutex_unlock(&locks[j->lock]);
        }
    }

    while (initialized)
        pthread_mutex_destroy(&locks[--initialized]);

    logline(2, "DAG ", failed ? "ABORTED" : "OK");
    return failed;
}