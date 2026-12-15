#include <cstdio>
int main() {
    int a = 3000000000;
    std::printf("int a = 3000000000;  实际存成 %d\n", a);
    int i = -1;
    unsigned int u = 10;
    std::printf("-1 < 10u ?  %s\n", (i < u) ? "true" : "false");
    std::printf("sizeof(int)=%zu   sizeof(size_t)=%zu\n", sizeof(int), sizeof(size_t));
    return 0;
}