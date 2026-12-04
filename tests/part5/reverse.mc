int reverse(int n) {
    int r = 0;
    while (n > 0) { r = r * 10 + n % 10; n = n / 10; }
    return r;
}
bool palindrome(int n) { return n == reverse(n); }
int main() {
    int n = read();
    while (n > 0) {
        print(reverse(n));
        if (palindrome(n)) print(1); else print(0);
        n = read();
    }
    return 0;
}
