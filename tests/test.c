#include <stdio.h>

int test(int x) {
    int y;
    if (x > 0) {
        y = x + 1;
    } else {
        y = x - 1;
    }
    return y;
}

int main() {
    int a = 10;
    int b = test(a);
    return 0;
}
