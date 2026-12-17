#include <cstdio>
#include "kvdb/kv_store.h"

int main() {
    kvdb::KVStore db("data/torn.wal");     // 启动：Recover 会跳过半截行
    kvdb::Status s = db.Put("k8", "v8");   // 然后追加一条新记录
    std::printf("put k8 -> %s\n", s.ok() ? "OK" : s.message().c_str());
    std::printf("map size now = %zu\n", db.size());
    return 0;
}
