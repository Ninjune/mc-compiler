int main() {
    int sum = 0;
    int count = 0;
    int x = read();
    while (x != 0) {
        sum = sum + x;
        count = count + 1;
        x = read();
    }
    print(count);
    print(sum);
    if (count > 0) print(sum / count);
    if (count > 0) print(sum % count);
    return 0;
}
