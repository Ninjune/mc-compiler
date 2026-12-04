bool isEven(int n) { if (n == 0) return true; return isOdd(n - 1); }
bool isOdd(int n) { if (n == 0) return false; return isEven(n - 1); }
int main() {
    if (isEven(3000)) print(1); else print(0);
    if (isOdd(2999)) print(1); else print(0);
    return 0;
}
