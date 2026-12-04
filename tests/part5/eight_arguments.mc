int mix(int a, bool b, int c, bool d, int e, bool f, int g, bool h) {
    int r = 0;
    if (b) r = r + a;
    if (d) r = r + c;
    if (f) r = r + e;
    if (h) r = r + g;
    return r;
}
int id(int x) { return x; }

int main() {
    print(mix(1, true, 2, false, 3, true, 4, false));
    print(mix(id(10), 1 < 2, id(20), id(1) == 1, id(30), false, id(40), !false));
    print(mix(mix(1, true, 1, true, 1, true, 1, true), true, 0, false, 0, false, 0, false));
    return 0;
}
