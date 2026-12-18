#include <cstdio>
#include <vector>
#include "kvdb/kv_store.h"

using namespace kvdb;

int main() {
    // 验收 1：crash.wal 恢复后 100 个 key
    KVStore db("data/crash.wal");
    std::vector<std::string> keys = db.Scan();
    std::printf("crash.wal: scan size = %zu\n", keys.size());
    for (int i = 0; i < 5 && i < (int)keys.size(); ++i)
        std::printf("  %s\n", keys[i].c_str());

    // 验收 2 和 3：全新文件 → 空库；再 Put 两条、删一条
    std::remove("data/scan_test.wal");
    KVStore db2("data/scan_test.wal");
    std::printf("empty: scan size = %zu\n", db2.Scan().size());
    db2.Put("b", "1");
    db2.Put("a", "2");
    db2.Erase("b");
    std::vector<std::string> k2 = db2.Scan();
    std::printf("after put/erase: scan size = %zu\n", k2.size());
    for (const auto& k : k2)
        std::printf("  %s\n", k.c_str());
    return 0;
}
