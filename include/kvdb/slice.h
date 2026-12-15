#pragma once
// Slice：不拥有内存的只读字节视图（LevelDB / RocksDB 里同名的类型）。
//
// 为什么不用 std::string 传 key/value？
//   std::string 是"拥有内存"的，每次传参都可能触发一次堆分配 + 一次 memcpy。
//   一次 get 请求里 key 会被传 3~4 层，全用 std::string 就是 3~4 次分配。
//   Slice 只有一个指针 + 一个长度（16 字节），拷贝它就是拷贝两个寄存器里的值。
//
// 代价（必须记住）：Slice 不负责内存，它指向的那块内存必须活到它被用完为止。
//   所以 Slice 只能出现在"调用期间"，绝对不能存起来当成员变量。
#include <cstring>
#include <string>

namespace kvdb {

class Slice {
public:
    Slice() : data_(""), size_(0) {}
    Slice(const char* d, size_t n) : data_(d), size_(n) {}
    // 从 std::string 构造：这里只存指针，不拷贝内容（注意：s 必须活得比 Slice 久）
    Slice(const std::string& s) : data_(s.data()), size_(s.size()) {}
    Slice(const char* s) : data_(s), size_(std::strlen(s)) {}

    const char* data() const { return data_; }
    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // 需要一份"自己的"内存时才调用它（明确写出拷贝，不偷偷发生）
    std::string ToString() const { return std::string(data_, size_); }

    // 按字节比较：先比公共长度部分，长度相同再比长度
    int compare(const Slice& b) const {
        const size_t min_len = (size_ < b.size_) ? size_ : b.size_;
        int r = std::memcmp(data_, b.data_, min_len);
        if (r == 0) {
            if (size_ < b.size_) return -1;
            if (size_ > b.size_) return 1;
        }
        return r;
    }
    // 数一数字符 c 在本文里出现了几次
    // 成员函数自带 this，所以不需要再收一个 Slice 参数；直接用 size_ / data_
    // 结尾的 const：承诺不修改对象本身，否则没法在 const Slice 上调用
    size_t Count(char c) const {
        size_t n = 0;
        for (size_t i = 0; i < size_; ++i) {
            if (data_[i] == c) {
                ++n;
            }
        }
        return n;
    }

private:
    const char* data_;
    size_t size_;
};

inline bool operator==(const Slice& a, const Slice& b) { return a.compare(b) == 0; }
inline bool operator!=(const Slice& a, const Slice& b) { return a.compare(b) != 0; }

}  // namespace kvdb
