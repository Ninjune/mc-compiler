int l3() { return 3; }
int fn(int x) {
    if (x > 0) { if (x > 1) return 2; } 
    while (x > 5) x = x - 1;
    return l3();
}
int main() { print(fn(1)); print(fn(2)); return 0; }
