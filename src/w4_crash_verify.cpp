#include <cstdio>
#include "kvdb/kv_store.h"

using namespace kvdb;

int main(){
    KVStore db("data/crash.wal");
    std::printf("recovered from WAL: %zu keys\n", db.size());
    return 0;
}