#include "head.h"
#include <dlfcn.h>

void *load_library(const char *path,
                   derivative_func **derivative,
                   euler_func **euler)
{
    void *library = dlopen(path, RTLD_LOCAL | RTLD_NOW);

    if (!library)
    {
        print("Library loading error\n");
        return 0;
    }

    derivative_func *d = dlsym(library, "cos_derivative");
    euler_func *f = dlsym(library, "e");

    if (!d || !f)
    {
        print("Function loading error\n");
        dlclose(library);
        return 0;
    }

    *derivative = d;
    *euler = f;

    return library;
}