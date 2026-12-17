#include <cstdio>
#include "kvdb/kv_store.h"

using namespace kvdb;

int main(int argc,char* argv[]){
    const char* path = (argc > 1) ? argv[1] : "data/crash.wal";
    KVStore db(path);


    std::printf("recovered from WAL: %zu keys\n", db.size());
    return 0;
}