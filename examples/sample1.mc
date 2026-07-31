int square(int x) {
    return x * x;
}

int main() {
    int i;
    int result;
    i = 1;

    while (i <= 5) {
        result = square(i);
        print result;
        i = i + 1;
    }

    for (int j = 0; j < 3; j = j + 1) {
        if (j == 1) {
            print j;
        } else {
            print 0;
        }
    }

    return 0;
}
