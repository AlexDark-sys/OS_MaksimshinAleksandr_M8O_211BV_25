#include "head.h"

int main(void)
{
    char str[256];
    int status;

    print("Library 1\n");
    print("1 a dx - derivative\n");
    print("2 x - Euler number\n");

    while ((status = read_line(str, sizeof(str))) != 0)
    {
        if (status == -1)
        {
            print("Read error\n");
            return 1;
        }

        if (status == -2)
        {
            print("Invalid line\n");
            continue;
        }

        int result = execute(str, cos_derivative, e);

        if (result == 0)
            print("Switching is unavailable\n");
        else if (result < 0)
            print("Invalid input\n");
    }

    return 0;
}