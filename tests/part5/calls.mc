int sum8(int a, int b, int c, int d, int e, int f, int g, int h) {
    return a + 2*b + 3*c + 4*d + 5*e + 6*f + 7*g + 8*h;
}

int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);
}

int power(int b, int e) {
    int r = 1;
    while (e > 0) {
        if (e % 2 == 1) r = r * b;
        b = b * b;
        e = e / 2;
    }
    return r;
}

int main() {
    int n = read();
    print(fib(n));
    print(sum8(1, 2, 3, 4, 5, 6, 7, 8));
    print(sum8(read(), read(), 0, 0, 0, 0, 0, 0));  // left to right
    print(power(3, 13));
    print(fib(fib(6)) * 1000000 + 2147);            // large constant
    print(2147483647 + 1);                           // wraps around
    return 0;
}
