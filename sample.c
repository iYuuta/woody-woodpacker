#include <stdio.h>

int main(int ac, char **av) {
    if (ac == 1)
        printf("%s\n", av[0]);
    else
        printf("%s\n", av[1]);
    return 0;
}
