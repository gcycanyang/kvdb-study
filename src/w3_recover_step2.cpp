#include <cstdio>
#include <cstring>
#include <map>
#include <string>

void ReplayWal(const char* path, std::map<std::string, std::string>& m) {
    FILE* fp = std::fopen(path, "rb");
    if (fp == nullptr) { std::printf("open failed\n"); return; }

    char buf[512];
    while (std::fgets(buf, 512, fp) != nullptr) {
        buf[std::strcspn(buf, "\r\n")] = '\0';   // 砍掉行尾的 \n（和可能有的 \r）

        char* op  = std::strtok(buf, "\t");       // 第 1 列：P 或 D
        char* key = std::strtok(nullptr, "\t");   // 第 2 列：key
        char* val = std::strtok(nullptr, "\t");   // 第 3 列：value（D 行没有，得到 nullptr）

        if (op == nullptr || key == nullptr) continue;

        if (op[0] == 'P') {
            m[key]=val;
            // 空①：把 key/value 放进 m
        } else if (op[0] == 'D') {
            m.erase(key);
            // 空②：把 key 从 m 删掉
        }
    }
    std::fclose(fp);
}

int main() {
    std::map<std::string, std::string> m;
    ReplayWal("D:/kvdb/data/kvdb.wal", m);

    std::printf("replayed, map size = %zu\n", m.size());
    for (auto& [k, v] : m) std::printf("  %s -> %s\n", k.c_str(), v.c_str());
    return 0;
}
