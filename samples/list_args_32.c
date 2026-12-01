#include <stdio.h>




int main(int c, char **v) {
	for (; c; c--)
		printf("%i:[%s]\n", c, v[c]);
}
