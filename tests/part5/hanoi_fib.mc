int hanoi(int n) { if (n == 0) return 0; return 2 * hanoi(n - 1) + 1; }
int moves(int n, int from, int to, int via) {
    if (n == 0) return 0;
    return moves(n - 1, from, via, to) + 1 + moves(n - 1, via, to, from);
}
int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }
int main() {
    print(hanoi(20));
    print(moves(10, 1, 3, 2));
    print(fib(18));
    return 0;
}
