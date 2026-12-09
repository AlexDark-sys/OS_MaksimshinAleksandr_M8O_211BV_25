#include "head.h"
#include <math.h>

float cos_derivative(float a, float dx)
{
    if (dx == 0)
        return NAN;

    return (cos((double)a + dx) - cos(a)) / dx;
}

float e(int x)
{
    if (x <= 0)
        return NAN;

    return pow(1.0 + 1.0 / x, x);
}