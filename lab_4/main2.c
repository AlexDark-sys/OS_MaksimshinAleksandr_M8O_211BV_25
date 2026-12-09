#include "head.h"
#include <dlfcn.h>

int main(void)
{
    const char *paths[] = {"./lib1.so", "./lib2.so"};

    int current = 0;
    int status;
    char str[256];

    derivative_func *derivative;
    euler_func *euler;

    void *library = load_library(paths[current],
                                 &derivative, &euler);

    if (!library)
        return 1;

    print("Library 1\n");
    print("0 - switch library\n");
    print("1 a dx - derivative\n");
    print("2 x - Euler number\n");

    while ((status = read_line(str, sizeof(str))) != 0)
    {
        if (status == -1)
        {
            print("Read error\n");
            break;
        }

        if (status == -2)
        {
            print("Invalid line\n");
            continue;
        }

        int result = execute(str, derivative, euler);

        if (result < 0)
            print("Invalid input\n");

        if (result == 0)
        {
            int next = 1 - current;

            void *new_library = load_library(paths[next],
                                             &derivative,
                                             &euler);

            if (!new_library)
                continue;

            dlclose(library);

            library = new_library;
            current = next;

            print(current == 0 ? "Library 1\n" :
                                 "Library 2\n");
        }
    }

    dlclose(library);

    return status == -1 ? 1 : 0;
}