int a0(int x) { return x + 1; }
int sp(int x) { return x * 2; }
int t0(int ra) { return a0(sp(ra)); }
int main() { print(t0(20)); return 0; }
