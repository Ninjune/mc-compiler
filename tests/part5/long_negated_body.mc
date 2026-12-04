// A loop whose condition starts with '!' and whose body is long. After the
// '!' is translated, the IF that leaves the loop jumps to the label after the
// body, which is more than 4 KiB of code away: further than a conditional
// branch (blt, beq, ...) can reach.
int main() {
    int n = read();
    bool even = n % 2 == 0;
    bool big = n > 100;
    bool done = false;
    int rounds = 0;
    while (!done) {
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        if (even) if (big) print(n); else print(rounds);
        if (!even) if (!big) print(rounds);
        rounds = rounds + 1;
        done = rounds == 2;
    }
    print(rounds);
    return 0;
}
