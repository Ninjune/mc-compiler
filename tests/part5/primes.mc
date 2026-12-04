bool isPrime(int n) {
    if (n < 2) return false;
    int d = 2;
    while (d * d <= n) {
        if (n % d == 0) return false;
        d = d + 1;
    }
    return true;
}

int main() {
    int limit = read();
    int count = 0;
    int last = 0;
    int n = 2;
    while (n <= limit) {
        if (isPrime(n)) { count = count + 1; last = n; }
        n = n + 1;
    }
    print(count);
    print(last);
    return 0;
}
