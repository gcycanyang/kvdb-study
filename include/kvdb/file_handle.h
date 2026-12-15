#pragma once
// FileHandle：用 RAII 管住一个 FILE*。
//
// RAII = Resource Acquisition Is Initialization（资源获取即初始化）。
//   一句话：把"资源的生命周期"绑在"对象的生命周期"上。
//   构造函数拿到资源，析构函数必然归还 —— 离开作用域就自动释放，不需要手写 close()。
//
// 这一条为什么重要：
//   手写 fclose() 的代码，一旦中途 return / 抛异常 / 提前 break，close 就漏了。
//   漏掉的句柄会一直占着文件，Windows 上还会导致文件删不掉（后面做崩溃恢复测试会直接撞上）。
//
// 三个必须同时遵守的规则（Rule of Three / Five）：
//   1) 析构函数要释放资源           → ~FileHandle()
//   2) 拷贝要禁掉（否则两份对象析构两次，double free）→ = delete
//   3) 移动要支持（否则不能放进容器、不能返回）      → 移动构造函数
#include <cstdio>
#include <utility>

namespace kvdb {

class FileHandle {
public:
    FileHandle() = default;
    FileHandle(const char* path, const char* mode) : fp_(std::fopen(path, mode)) {}
    ~FileHandle() { if (fp_ != nullptr) std::fclose(fp_); }

    // 规则 2：禁止拷贝。拷贝一个句柄意味着两个对象都以为自己是主人。
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    // 规则 3：允许移动 —— "所有权的转移"，而不是"资源的复制"。
    //   noexcept 决定的是"容器扩容时用 move 还是 copy"，不是"能不能编过"：
    //   move 可能抛 且 copy 可用 → 选 copy（强异常保证）；copy 被 delete → 只能用 move。
    //   对我们这种禁拷贝的类型，必须标 noexcept，否则扩容时只能调用可能抛的 move。
    FileHandle(FileHandle&& other) noexcept : fp_(other.fp_) { other.fp_ = nullptr; }
    FileHandle& operator=(FileHandle&& other) noexcept {
        if (this != &other) {
            if (fp_ != nullptr) std::fclose(fp_);   // 先释放自己原来的
            fp_ = other.fp_;
            other.fp_ = nullptr;                    // 把源对象置空，防止它析构时再关一次
        }
        return *this;
    }

    FILE* get() const { return fp_; }
    bool valid() const { return fp_ != nullptr; }
    void Close() {
        if (fp_ != nullptr) { std::fclose(fp_); fp_ = nullptr; }
    }

private:
    FILE* fp_ = nullptr;
};

}  // namespace kvdb
