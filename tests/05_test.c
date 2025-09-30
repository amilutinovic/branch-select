int test5(int a, int b, int cond) {
    int x, y;
    if (cond) {
        x = a + 1;
        y = b + 1;
    } else {
        x = a - 1;
        y = b - 1;
    }
    return x + y;
}
