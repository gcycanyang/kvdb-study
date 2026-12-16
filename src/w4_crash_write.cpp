#include <cstdio>
#include <cstdlib>
#include <string>
#include <windows.h>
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
    TerminateProcess(GetCurrentProcess(), 1);
    //std::_Exit(1);
    return 0;
}