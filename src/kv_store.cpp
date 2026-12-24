#include "kvdb/kv_store.h"

#include <cstdio>
#include <utility>
#include <cstring>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <string>
#include "kvdb/crc32.h"

namespace kvdb {
    //匿名命名空间，两个分支，windows和其他
    namespace{
        long long FileSize(FILE* fp){
#ifdef _WIN32
            return _filelengthi64(_fileno(fp));// Windows：直接问
#else
            const long long cur=ftello(fp);// ① 记下现在读到哪了
            fseeko(fp,0,SEEK_END);// ② 读位置跳到文件末尾
            const long long end=ftello(fp);// ③ 此时读位置 = 文件长度
            fseeko(fp,cur,SEEK_SET);// ④ 把读位置挪回 ① 的 cur
            return end;
#endif
        }
        void TruncateFile(FILE* fp,long long size){
#ifdef _WIN32
            _chsize_s(_fileno(fp),size);// Windows：把 fd 的文件大小改成 size
#else
            ftruncate(fileno(fp),(off_t)size);// Linux：同一件事
#endif
        }
    }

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
    const long long file_len= FileSize(fp);
    if(file_len==0){
        wal_bytes_=0;
        return;
    }
    char magic[4];
    if(file_len<4||std::fread(magic,1,4,fp)!=4||std::memcmp(magic,"KVW1",4)!=0){
        status_=Status::Corruption("bad wal magic");
        return;
    }
    long long good=4;
    while(good<file_len){
        const long long remain=file_len-good;
        if(remain<8)break;
        uint32_t length=0,crc=0;
        std::fread(&length,4,1,fp);
        std::fread(&crc,4,1,fp);

        if(length==0||length>64u*1024u*1024u){
            status_=Status::Corruption("bad record length");
            return;
        }
        if(remain<8+(long long)length)break;

        std::vector<char>payload(length);
        std::fread(payload.data(),1,length,fp);

        if(Crc32(payload.data(),length)!=crc){
            status_=Status::Corruption("crc mismatch");
            return;
        }

        if(length<9){status_=Status::Corruption("payload too short");
            return;}
        const char op=payload[0];
        uint32_t klen=0,vlen=0;
        std::memcpy(&klen,payload.data()+1,4);
        if(klen>length-9){ status_=Status::Corruption("bad key length");
            return;}
        std::memcpy(&vlen,payload.data()+5+klen,4);
        if(5+(long long)klen+4+(long long)vlen !=(long long)length){
            status_=Status::Corruption("bad value length");
            return;
        }
        const std::string key(payload.data()+5,klen);
        if(op=='P'){
            map_[key]=std::string(payload.data()+9+klen,vlen);
        }else if(op=='D'){
            map_.erase(key);
            }else{
            status_=Status::Corruption("bad op");
            return;

        }
        good+=8+(long long)length;
    }
    if(good<file_len)TruncateFile(fp,good);
    wal_bytes_=(uint64_t)good;
}
Status KVStore::AppendWal(char op, const Slice& key, const Slice& value) {
    if (!wal_enabled_) return Status::OK();// 纯内存模式，不写日志
    if (!wal_.valid()) return Status::IOError("wal open failed");   // 开了但打不开：报错
    if(wal_failed_)return Status::IOError("wal failed,writes disabled");
    // ... 下面不动
    FILE* fp=wal_.get();
    // 首次写：空文件先补 4 字节魔数（用文件真实长度判断，不用 wal_bytes_）
    if(FileSize(fp)==0){
        if(std::fwrite("KVW1",1,4,fp)!=4){
            wal_failed_=true;
            return Status::IOError("magic write failed");
        }
        wal_bytes_+=4;
    }
    const uint32_t klen=(uint32_t)key.size();
    const uint32_t vlen=(uint32_t)value.size();
    const uint32_t payload_len=1+4+klen+4+vlen;
    if(payload_len>64u*1024u*1024u) return Status::Invalid("record too large");

    std::vector<char> buf(8+payload_len); //整条记录一个buffer
    char* p =buf.data()+8; //前8字节留给length和crc

    *p++=op;
    std::memcpy(p,&klen,4);p+=4;
    std::memcpy(p,key.data(),klen);p+=klen;
    std::memcpy(p,&vlen,4);p+=4;
    std::memcpy(p,value.data(),vlen);p+=vlen;

    const uint32_t  crc= Crc32(buf.data()+8,payload_len);
    std::memcpy(buf.data(),&payload_len,4);
    std::memcpy(buf.data()+4,&crc,4);

    const size_t written=std::fwrite(buf.data(),1,buf.size(),fp);
    if(written!=buf.size()){
        wal_failed_=true;
        return Status::IOError("short write to WAL");
    }
    if(std::fflush(fp)!=0){
        wal_failed_= true;
        return Status::IOError("fflush failed");
    }
    wal_bytes_+=written;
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
