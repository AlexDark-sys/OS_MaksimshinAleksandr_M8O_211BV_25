#include "head.h"
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <ctype.h>

void print(const char *str)
{
    size_t size = strlen(str);

    while (size > 0)
    {
        ssize_t n = write(STDOUT_FILENO, str, size);

        if (n <= 0)
            return;

        str += n;
        size -= n;
    }
}

void print_float(float value)
{
    if (!isfinite(value))
    {
        print("Calculation error\n");
        return;
    }

    double x = value;

    if (x < 0)
    {
        print("-");
        x = -x;
    }

    if (x >= (double)LLONG_MAX)
    {
        print("Result is too large\n");
        return;
    }

    long long whole = (long long)x;
    int fraction = (int)((x - whole) * 1000000 + 0.5);

    if (fraction == 1000000)
    {
        whole++;
        fraction = 0;
    }

    char buffer[32];
    int i = 0;

    do
    {
        buffer[i++] = '0' + whole % 10;
        whole /= 10;
    }
    while (whole > 0);

    while (i > 0)
    {
        char c[2] = {buffer[--i], '\0'};
        print(c);
    }

    print(".");

    for (int d = 100000; d > 0; d /= 10)
    {
        char c[2] = {'0' + fraction / d % 10, '\0'};
        print(c);
    }

    print("\n");
}

int read_line(char *str, int size)
{
    int i = 0;
    int invalid = 0;
    char c;
    ssize_t n;

    while ((n = read(STDIN_FILENO, &c, 1)) > 0)
    {
        if (c == '\n')
            break;

        if (i < size - 1 && c != '\0')
            str[i++] = c;
        else
            invalid = 1;
    }

    str[i] = '\0';

    if (n < 0)
        return -1;

    if (invalid)
        return -2;

    return n > 0 || i > 0;
}

int execute(char *str, derivative_func *derivative,
            euler_func *euler)
{
    char *end;
    long command = strtol(str, &end, 10);

    if (str == end ||
        (*end && !isspace((unsigned char)*end)))
        return -1;

    str = end;

    switch (command)
    {
        case 0:
            while (isspace((unsigned char)*str))
                str++;

            return *str == '\0' ? 0 : -1;

        case 1:
        {
            float a = strtof(str, &end);

            if (str == end ||
                !isspace((unsigned char)*end))
                return -1;

            str = end;

            float dx = strtof(str, &end);

            if (str == end || !isfinite(a) ||
                !isfinite(dx) || dx == 0)
                return -1;

            while (isspace((unsigned char)*end))
                end++;

            if (*end)
                return -1;

            print_float(derivative(a, dx));
            return 1;
        }

        case 2:
        {
            long x = strtol(str, &end, 10);

            if (str == end || x <= 0 || x > INT_MAX)
                return -1;

            while (isspace((unsigned char)*end))
                end++;

            if (*end)
                return -1;

            print_float(euler((int)x));
            return 1;
        }

        default:
            return -1;
    }
}