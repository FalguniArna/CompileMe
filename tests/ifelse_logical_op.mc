#include <stdio.h>

int classify(int score) {
    if (score >= 90) {
        return 1;
    } else if (score >= 60 && score < 90) {
        return 2;
    } else if (score < 60 || score == 0) {
        return 3;
    }
    return 0;
}

int main() {
    printf("%d\n", classify(95));
    printf("%d\n", classify(75));
    printf("%d\n", classify(40));
    return 0;
}