#include <cstdio>
#include <cstdlib>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "kvdb/kv_store.h"
using namespace kvdb;
int main(){
    KVStore db("data/crash.wal");
    int ok=0;
    for(int i=0;i<100;++i){
        std::string k="key" +std::to_string(i);
        std::string v="v"+std::to_string(i);
        if(db.Put(k,v).ok())++ok;
    }
    std::printf("acknowledged OK:%d / 100\n",ok);
    std::fflush(stdout);
    #ifdef _WIN32
    TerminateProcess(GetCurrentProcess(), 1);
#else
    std::_Exit(1);   // Linux：_Exit 不刷 stdio 缓冲区；每条 Put 都 fflush 过了，数据已在磁盘
#endif
    return 0;
}