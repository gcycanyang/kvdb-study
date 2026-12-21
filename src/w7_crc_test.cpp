#include "kvdb/crc32.h"
#include <cstdio>
#include <cstring>

int main() {
    const char* s = "123456789";
    std::printf("%08X\n", kvdb::Crc32(s, std::strlen(s)));
    std::printf("%08X\n", kvdb::Crc32("", 0));
    std::printf("%08X\n", kvdb::Crc32("hello", 5));
    return 0;
}
