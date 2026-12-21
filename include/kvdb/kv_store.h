#pragma once
// KVStore：今天只做内存版（std::unordered_map），但接口按"将来会变成真存储"来设计。
//
// 三个设计选择，都是为了 W6 换 LSM 的时候不用改调用方：
//   1) key/value 用 Slice 传（不拷贝，省分配）
//   2) 返回 Status（失败有原因，不是 bool）
//   3) 每次写都先落一条 WAL（Write-Ahead Log，预写日志）——今天先写文件，
//      明天换 LSM 时，恢复逻辑直接复用
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "kvdb/file_handle.h"
#include "kvdb/slice.h"
#include "kvdb/status.h"

namespace kvdb {

class KVStore {
public:
    // wal_path 为空字符串 = 不开 WAL（纯内存模式，压测用）
    explicit KVStore(std::string wal_path = "");
    ~KVStore();

    // 不允许拷贝：里面握着文件句柄
    KVStore(const KVStore&) = delete;
    KVStore& operator=(const KVStore&) = delete;

    Status Put(const Slice& key, const Slice& value);
    Status Get(const Slice& key, std::string* value) const;   // 输出参数，省一次拷贝
    Status Erase(const Slice& key);
    std::vector<std::string> Scan() const;

    size_t size() const { return map_.size(); }
    uint64_t wal_bytes() const { return wal_bytes_; }

private:
    Status status_;
    bool wal_failed_=false;

    std::string wal_path_;
    void Recover();
    // [写路径] 追加一条记录到 WAL。格式：op<TAB>key<TAB>value<NEWLINE>
    // 今天的格式很笨（明文 + 分隔符），W6 会换成 长度前缀 + CRC 校验
    Status AppendWal(char op, const Slice& key, const Slice& value);

    std::unordered_map<std::string, std::string> map_;
    FileHandle wal_;
    uint64_t wal_bytes_ = 0;
    bool wal_enabled_=false;
};

}  // namespace kvdb
