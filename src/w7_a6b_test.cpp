#include "kvdb/kv_store.h"
#include <cstdio>
#include <iostream>
#include <string>

int main(){
    {
    kvdb::KVStore bad("data/no_such_dir/x.wal");
    std::string v="untouched";

    kvdb::Status s1 = bad.Put("k", "v");
    kvdb::Status s2 = bad.Get("k", &v);
    kvdb::Status s3 = bad.Erase("k");

    std::cout << "Put   : code=" << (int)s1.code() << " msg=" << s1.message() << "\n";
    std::cout << "Get   : code=" << (int)s2.code() << " msg=" << s2.message() << "\n";
    std::cout << "Erase : code=" << (int)s3.code() << " msg=" << s3.message() << "\n";
    std::cout << "v=" << v << "\n";
}

// 场景 2：正常的库，照常工作
{
std::remove("data/a6b_ok.wal");
kvdb::KVStore ok("data/a6b_ok.wal");
kvdb::Status p = ok.Put("k1", "v1");
std::string v;
kvdb::Status g = ok.Get("k1", &v);
kvdb::Status m = ok.Get("nope", &v);
std::cout << "ok.Put ok=" << p.ok()<< " Get ok=" << g.ok() << " v=" << v<< " missing IsNotFound=" << m.IsNotFound() << "\n";
}
return 0;

}