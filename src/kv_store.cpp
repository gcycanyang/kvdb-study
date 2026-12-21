#include "kvdb/kv_store.h"

#include <cstdio>
#include <utility>
#include <cstring>
#include <io.h>
#include <string>

namespace kvdb {

KVStore::KVStore(std::string wal_path) {
    wal_path_=wal_path;
    if (!wal_path.empty()) {
        wal_enabled_=true;
// 打开 WAL：a = 追加（不覆盖旧日志），b = 二进制（Windows 不转换 \n）
        // 这里其实只是取 c_str()，但养成"能搬就不拷"的习惯
        wal_ = FileHandle(wal_path.c_str(), "ab");
        if(wal_.valid()){Recover();}
        else{
            status_=Status::IOError("wal open failed");
        }
    }
}

KVStore::~KVStore() = default;   // wal_ 是 FileHandle，析构时自动 fclose

void KVStore::Recover() {
    FileHandle reader(wal_path_.c_str(),"rb+");
    if(!reader.valid()){
        status_=Status::IOError("recover open failed");
        return;
    }
    FILE* fp=reader.get();
    char buf[512];
    long long good=0;
    std::string line;
    while(std::fgets(buf,512,fp)!= nullptr){
        line+=buf;
        if(line.empty()||line.back()!='\n'){
            if(std::feof(fp)){
                _chsize_s(_fileno(fp), good);
                break;
            }
            continue;
        }
        good+=(long long)line.size();
        line.pop_back();
        if(!line.empty()&&line.back()=='\r')line.pop_back();

        char* op=std::strtok(&line[0],"\t");
        char* key=std::strtok(nullptr,"\t");
        char* val=std::strtok(nullptr,"\t");
        if(op!= nullptr&&key!= nullptr) {
            if (op[0] == 'P') {
                map_[key] = val ? val : "";
            } else if (op[0] == 'D') {
                map_.erase(key);
            }
        }
        line.clear();
    }
    wal_bytes_=(uint64_t)good;
}
Status KVStore::AppendWal(char op, const Slice& key, const Slice& value) {
    if (!wal_enabled_) return Status::OK();// 纯内存模式，不写日志
    if (!wal_.valid()) return Status::IOError("wal open failed");   // 开了但打不开：报错
    if(wal_failed_)return Status::IOError("wal failed,writes disabled");
    // ... 下面不动
    FILE* fp = wal_.get();
    size_t written = 0;
    written += std::fwrite(&op, 1, 1, fp);
    written += std::fwrite("\t", 1, 1, fp);
    written += std::fwrite(key.data(), 1, key.size(), fp);
    written += std::fwrite("\t", 1, 1, fp);
    written += std::fwrite(value.data(), 1, value.size(), fp);
    written += std::fwrite("\n", 1, 1, fp);

    const size_t expect = 3 + key.size() + value.size() + 1;
    if (written != expect){ wal_failed_= true; return Status::IOError("short write to WAL");}   //`fwrite` 负责把字节交给缓冲区
    if (std::fflush(fp) != 0){    wal_failed_= true; return Status::IOError("fflush failed");}//**预防崩溃**把fp中的缓冲区推给操作系统写进文件。`fflush` 负责让缓冲区落地


    wal_bytes_ += written;
    return Status::OK();
}

Status KVStore::Put(const Slice& key, const Slice& value) {
    if(!status_.ok()) return status_;
    if (key.empty()) return Status::Invalid("empty key");

    // 顺序很重要：先写日志，再改内存。
    // 反过来（先改内存再写日志）就会在两步之间崩溃时丢数据。
    Status s = AppendWal('P', key, value);
    if (!s.ok()) return s;

    // 这里才发生唯一一次拷贝：map 需要自己持有一份 key/value
    map_[key.ToString()] = value.ToString();
    return Status::OK();
}

Status KVStore::Get(const Slice& key, std::string* value) const {
    if(!status_.ok()) return status_;
    auto it = map_.find(key.ToString());   // C++17 之前 unordered_map 不支持透明查找，只能先转 string
    if (it == map_.end()) return Status::NotFound("key not found");
    *value = it->second;                   // 一次拷贝到调用方提供的 buffer
    return Status::OK();
}

Status KVStore::Erase(const Slice& key) {
    if(!status_.ok()) return status_;

    auto it = map_.find(key.ToString());
    if (it == map_.end()) return Status::NotFound("key not found");

    Status s = AppendWal('D', key, Slice());
    if (!s.ok()) return s;

    map_.erase(it);
    return Status::OK();
}
    std::vector<std::string> KVStore::Scan() const {
        std::vector<std::string> keys;
        // 遍历 map_，把每个 kv.first 放进 keys
        for(const auto& kv:map_){
            keys.push_back(kv.first);
        }


        return keys;
    }

}  // namespace kvdb
