int f(int seed) {
    int v1 = seed + 1;   int v2 = v1 * 2;   int v3 = v2 + v1;  int v4 = v3 - 4;
    int v5 = v4 * v4;    int v6 = v5 % 97;  int v7 = v6 + v2;  int v8 = v7 / 3;
    int v9 = v8 + v1;    int v10 = v9 * 5;  int v11 = v10 - v3; int v12 = v11 % 11;
    int v13 = v12 + v4;  int v14 = v13 * 2; int v15 = v14 + v5; int v16 = v15 - v6;
    int v17 = v16 + v7;  int v18 = v17 % 1000; int v19 = v18 + v8; int v20 = v19 - v9;
    int v21 = v20 + v10; int v22 = v21 * 3; int v23 = v22 - v11; int v24 = v23 + v12;
    int v25 = v24 % 777; int v26 = v25 + v13; int v27 = v26 - v14; int v28 = v27 + v15;
    int v29 = v28 * 2;   int v30 = v29 - v16;
    return v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9 + v10 + v11 + v12 + v13 + v14 + v15
         + v16 + v17 + v18 + v19 + v20 + v21 + v22 + v23 + v24 + v25 + v26 + v27 + v28
         + v29 + v30;
}

int main() {
    print(f(1));
    print(f(17));
    print(f(f(2) % 50));
    return 0;
}
