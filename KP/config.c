#include "dag.h"
#include <string.h>
#include <ctype.h>

static char *trim(char *s)
{
    while (*s == ' ') s++;
    size_t n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\r')) s[--n] = 0;
    return s;
}

static int identifier(char *s)
{
    if (!isalpha((unsigned char)*s)) return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-') return 0;
    return 1;
}

static int list(char *s, char **items)
{
    size_t n = strlen(s);
    if (n < 2 || *s != '[' || s[n - 1] != ']') return -1;

    s[n - 1] = 0;
    s = trim(s + 1);

    int count = 0;
    if (!*s) return 0;

    while (s) {
        char *next = strchr(s, ',');
        if (next) *next++ = 0;

        char *item = trim(s);
        if (!identifier(item) || count == MAX) return -1;

        for (int i = 0; i < count; i++)
            if (!strcmp(items[i], item)) return -1;

        items[count++] = item;
        s = next;
    }

    return count;
}

static char *command(char *s)
{
    if (*s != '\'') return NULL;

    char *out = s++;
    char *start = out;

    while (*s) {
        if (*s == '\'') {
            s++;
            if (!*s) {
                *out = 0;
                return *trim(start) ? start : NULL;
            }
            if (*s != '\'') return NULL;
        }
        *out++ = *s++;
    }

    return NULL;
}

const char *parse(Graph *g, char *data)
{
    int jobs = 0, names = 0;
    Job *j = NULL;
    char *save;

    for (char *line = strtok_r(data, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        char *s = trim(line);
        if (!*s || *s == '#') continue;
        if (strchr(line, '\t')) return "Tabs are forbidden";

        int indent = s - line;

        if (!indent) {
            j = NULL;

            if (!strncmp(s, "limit: ", 7) && !g->limit) {
                s = trim(s + 7);
                if (*s == '0') return "Invalid limit";

                for (; *s; s++) {
                    if (!isdigit((unsigned char)*s)) return "Invalid limit";
                    g->limit = g->limit * 10 + (*s - '0');
                    if (g->limit > MAX) return "Limit exceeds 128";
                }
            }
            else if (!strncmp(s, "mutexes: ", 9) && !names) {
                names = 1;
                g->locks = list(trim(s + 9), g->names);
                if (g->locks < 0) return "Invalid mutex list";
            }
            else if (!strcmp(s, "jobs:") && !jobs)
                jobs = 1;
            else
                return "Invalid or duplicate root key";
        }
        else if (indent == 2 && jobs && !strncmp(s, "- id: ", 6)) {
            if (g->n == MAX) return "Too many jobs";

            j = &g->jobs[g->n++];
            j->id = trim(s + 6);
            if (!identifier(j->id)) return "Invalid job id";
            j->count = -1;
        }
        else if (indent != 4 || !j)
            return "Invalid indentation or job";
        else if (!strncmp(s, "cmd: ", 5) && !j->command) {
            j->command = command(trim(s + 5));
            if (!j->command) return "Invalid cmd";
        }
        else if (!strncmp(s, "deps: ", 6) && j->count == -1) {
            j->count = list(trim(s + 6), j->deps);
            if (j->count < 0) return "Invalid dependency list";
        }
        else if (!strncmp(s, "mutex: ", 7) && !j->mutex)
            j->mutex = trim(s + 7);
        else
            return "Invalid or duplicate job key";
    }

    return g->n && g->limit ? NULL : "Missing jobs or limit";
}

const char *validate(Graph *g)
{
    int n = g->n, degree[MAX], queue[MAX], head = 0, tail = 0, sinks = 0;

    for (int i = 0; i < n; i++) {
        Job *j = &g->jobs[i];
        if (!j->command) return "Missing cmd";

        for (int k = 0; k < i; k++)
            if (!strcmp(j->id, g->jobs[k].id)) return "Duplicate id";

        j->lock = -1;

        if (j->mutex) {
            for (int k = 0; k < g->locks; k++)
                if (!strcmp(j->mutex, g->names[k])) j->lock = k;
            if (j->lock < 0) return "Unknown mutex";
        }

        for (int d = 0; d < j->count; d++) {
            int k = 0;
            while (k < n && strcmp(g->jobs[k].id, j->deps[d])) k++;
            if (k == n) return "Unknown dependency";
            g->edge[k][i] = 1;
            j->left++;
        }

        degree[i] = j->left;
        if (!degree[i]) queue[tail++] = i;
    }

    if (!tail) return "No start (cycle)";

    while (head < tail) {
        int u = queue[head++], out = 0;

        for (int v = 0; v < n; v++)
            if (g->edge[u][v]) {
                out++;
                if (!--degree[v]) queue[tail++] = v;
            }

        if (!out) sinks++;
    }

    if (tail < n) return "Cycle";
    if (!sinks) return "No finish";

    int seen[MAX] = { 1 };
    head = 0;
    tail = 1;
    queue[0] = 0;

    while (head < tail) {
        int u = queue[head++];

        for (int v = 0; v < n; v++)
            if (!seen[v] && (g->edge[u][v] || g->edge[v][u])) {
                seen[v] = 1;
                queue[tail++] = v;
            }
    }

    return tail == n ? NULL : "Disconnected graph";
}