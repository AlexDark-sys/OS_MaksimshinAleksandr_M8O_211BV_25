#ifndef HEAD_H
#define HEAD_H

typedef float derivative_func(float, float);
typedef float euler_func(int);

float cos_derivative(float a, float dx);
float e(int x);

void print(const char *str);
void print_float(float value);
int read_line(char *str, int size);

int execute(char *str, derivative_func *derivative,
            euler_func *euler);

void *load_library(const char *path,
                   derivative_func **derivative,
                   euler_func **euler);

#endif