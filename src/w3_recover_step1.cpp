#include <cstdio>

void DumpWal(const char* path) {
    FILE* fp = std::fopen(path, "rb");        // "rb" = 只读二进制
    if (fp == nullptr) {
        std::printf("open failed: %s\n", path);
        return;
    }

    char buf[512];
    int line_no = 0;

    while (std::fgets(buf,512,fp)!= nullptr) {
        std::printf("%d:%s",line_no,buf);
        line_no++;
        // ② 这里填：打印行号和 buf
    }

    std::fclose(fp);
}

int main() {
    DumpWal("D:/kvdb/data/kvdb.wal");         // 用绝对路径，绕开工作目录问题
    return 0;
}
