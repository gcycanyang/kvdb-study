#include <cstdio>
#include <cstring>
#include <string>
#include "kvdb/kv_store.h"

using namespace kvdb;

int main(int argc,char* argv[]){
    if(argc<2){
        std::fprintf(stderr,"usage:kvcli put <key> <value> |kvcli get <key>\n");
        return 1;
    }

    if(std::strcmp(argv[1],"put")==0){
        if(argc!=4){
            std::fprintf(stderr,"usage kvcli put <key> <value>\n");
            return 1;

        }
        KVStore db("data/kvcli.wal");
        Status s=db.Put(argv[2],argv[3]);
        if(!s.ok()){
            std::fprintf(stderr,"put failed:%s\n",s.message().c_str());
            return 1;
        }
        return 0;
    }

    if(std::strcmp(argv[1],"get")==0){
        if(argc!=3){
            std::fprintf(stderr,"usage:kvcli get <key>\n");
            return 1;
        }
        KVStore db("data/kvcli.wal");
        std::string  value;
        Status s=db.Get(argv[2],&value);
        if(!s.ok()){
            std::fprintf(stderr,"get failed:%s\n",s.message().c_str());
            return 1;
        }
        std::printf("%s\n",value.c_str());
        return 0;
    }
    std::fprintf(stderr,"unknown command:%s\n",argv[1]);
    return 1;
}