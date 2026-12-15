#include <cstdio>
int main() {
    int a = 3000000000;
    unsigned ua = (unsigned)a;
    std::printf("3000000000 的位模式      : 0x%08X\n", ua);
    std::printf("同一串二进制, 按 signed 读: %d\n", a);
    std::printf("同一串二进制, 按 unsigned读: %u\n\n", ua);

    int m = -1;
    unsigned um = (unsigned)m;
    std::printf("-1 的位模式              : 0x%08X\n", um);
    std::printf("同一串二进制, 按 signed 读: %d\n", m);
    std::printf("同一串二进制, 按 unsigned读: %u\n\n", um);

    std::printf("sizeof(const int)=%zu  sizeof(int)=%zu\n", sizeof(const int), sizeof(int));
    return 0;
}