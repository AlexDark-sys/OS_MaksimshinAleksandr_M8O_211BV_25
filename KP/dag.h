#ifndef DAG_H
#define DAG_H
#include <sys/types.h>
#define MAX 128
typedef struct {
    char *id, *command, *mutex;
    char *deps[MAX];
    int count, lock, left;
    pid_t pid; /* 0 ожидает, >0 работает, -1 завершена */
} Job;
typedef struct {
    Job jobs[MAX];
    char *names[MAX];
    int n, locks, limit;
    unsigned char edge[MAX][MAX];
} Graph;
const char *parse(Graph *g, char *data);
const char *validate(Graph *g);
#endif
