#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
#include "kvdb/kv_store.h"

using namespace kvdb;

#ifdef _WIN32

std::string AnsiToUtf8(const char* s){
    int wlen= MultiByteToWideChar(CP_ACP,0,s,-1, nullptr,0);
    std::wstring w((size_t)wlen,L'\0');
    MultiByteToWideChar(CP_ACP,0,s,-1,w.data(),wlen);

    int ulen= WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1, nullptr,0, nullptr, nullptr);
    std::string u((size_t)ulen,L'\0');
    WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,u.data(),ulen, nullptr, nullptr);
    u.pop_back();
    return u;
}
#endif

int main(int argc,char* argv[]){
#ifdef _WIN32
    std::vector<std::string> argbuf;
    argbuf.reserve((size_t)argc);
    for(int i=0;i<argc;++i)argbuf.push_back(AnsiToUtf8(argv[i]));
    for(int i=0;i<argc;++i)argv[i]=argbuf[i].data();
#endif
    if(argc<2){
        std::fprintf(stderr,"usage:kvcli put <key> <value> |kvcli get <key> | kvcli del <key> |kvcli scan\n");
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
    if(std::strcmp(argv[1],"del")==0){
        if(argc!=3){
            std::fprintf(stderr,"usage kvcli del <key>\n");
            return 1;
        }
        KVStore db("data/kvcli.wal");
        Status s=db.Erase(argv[2]);
        if(!s.ok()){
            std::fprintf(stderr,"del failed:%s\n",s.message().c_str());
            return 1;
        }
        return 0;
    }
    if(std::strcmp(argv[1],"scan")==0){
        if(argc!=2){
            std::fprintf(stderr,"usage kvcli scan\n");
            return 1;
        }
        KVStore db("data/kvcli.wal");
        std::vector<std::string> keys =db.Scan();
        for(const auto& k:keys){
            std::printf("%s\n",k.c_str());
        }
        return 0;
    }
    std::fprintf(stderr,"unknown command:%s\n",argv[1]);
    return 1;
}