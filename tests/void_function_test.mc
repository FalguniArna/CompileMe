#include <stdio.h>

void greet() {
    printf("Hello!\n");
}

int main() {
    int i;
    i = 0;
    while (i < 3) {
        greet();
        i = i + 1;
    }
    return 0;
}