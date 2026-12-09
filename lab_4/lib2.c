#include "head.h"
#include <math.h>

float cos_derivative(float a, float dx)
{
    if (dx == 0)
        return NAN;

    return (cos((double)a + dx) -
            cos((double)a - dx)) / (2.0 * dx);
}

float e(int x)
{
    if (x <= 0)
        return NAN;

    double sum = 1;
    double term = 1;

    for (int i = 1; i <= x; i++)
    {
        term /= i;

        if (sum + term == sum)
            break;

        sum += term;
    }

    return sum;
}