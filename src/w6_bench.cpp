#include <chrono>
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <string>
#include "kvdb/file_handle.h"
#include "kvdb/kv_store.h"


using namespace kvdb;
using Clock =std::chrono::steady_clock;

static double ms_since(Clock::time_point t0){
    return std::chrono::duration<double,std::milli>(Clock::now()-t0).count();

}
static void bench(int n){
    const std::string path="data/bench_"+std::to_string(n)+".wal";
    std::remove(path.c_str());
    int put_failed=0;
    std::string first_err;

    double put_ms=0,get_ms=0;
    {
        KVStore db(path);

        Clock::time_point t0=Clock::now();
        for(int i=0;i<n;++i){
            Status s=db.Put("k"+std::to_string(i),"v"+std::to_string(i));
            if(!s.ok()){
                ++put_failed;
                if(first_err.empty())first_err=s.message();
            }
        }
        put_ms= ms_since(t0);
        std::string val;
        t0=Clock::now();
        for(int i=0;i<n;++i)
            db.Get("k"+std::to_string(i),&val);
        get_ms= ms_since(t0);
    }

    Clock::time_point t0=Clock::now();
    KVStore reopened(path);
    double rec_ms=ms_since(t0);

    t0=Clock ::now();
    KVStore reopened2(path);
    double rec2_ms= ms_since(t0);

    long long file_bytes=-1;
    {
        FileHandle f(path.c_str(),"rb");
        #ifdef _WIN32
        if(f.valid()) file_bytes=_filelength(_fileno(f.get()));
#else
        if(f.valid()){
            FILE* fp=f.get();
            const long long cur=ftello(fp);
            fseeko(fp,0,SEEK_END);
            file_bytes=ftello(fp);
            fseeko(fp,cur,SEEK_SET);
        }
#endif
    }
    std::printf("N=%d\n", n);
    std::printf("  Put      %8.2f ms   %10.0f ops/s   failed=%d %s\n",
                put_ms, n / put_ms * 1000.0, put_failed, first_err.c_str());

    std::printf("  Get      %8.2f ms   %10.0f ops/s\n", get_ms, n / get_ms * 1000.0);
    std::printf("  Recover  %8.2f ms   (second open %8.2f ms)\n", rec_ms, rec2_ms);
    std::printf("  file=%lld bytes  size()=%zu  wal_bytes()=%llu\n",
                file_bytes, reopened.size(), (unsigned long long)reopened.wal_bytes());
}

int main(){
    for(int n:{1000,10000,100000}) bench(n);
    return 0;
}