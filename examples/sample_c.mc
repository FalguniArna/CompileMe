#include <stdio.h>
#define PI 3.1416

int square(int x) {
    return x * x;
}

int main() {
    for (int i = 1; i <= 3; i++) {
        printf("Square: %d\n", square(i));
    }

    int n;
    scanf("%d", &n);

    printf("%d\n", n);
    printf("PI approximate is: %f", PI);

    return 0;
}