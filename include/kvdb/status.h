#pragma once
// Status：所有接口的返回值类型。
// 为什么要自己造一个，而不是返回 bool 或者抛异常？
//   1) bool 丢信息 —— 失败了你不知道是"没找到"还是"磁盘坏了"；
//   2) 异常在高性能路径上是隐患（栈展开有成本，而且项目里通常禁 RTTI/异常）；
//   3) 这个类型几乎零成本：正常路径只存一个枚举，msg_ 只在出错时才有内容。
#include <string>
#include <utility>

namespace kvdb {

enum class Code {
    kOk = 0,
    kNotFound = 1,
    kIOError = 2,
    kInvalidArgument = 3,
    kCorruption = 4,
};

class Status {
public:
    Status() = default;                        // 默认构造 = OK，这是有意的约定

    static Status OK() { return Status(); }
    static Status NotFound(const std::string& m) { return Status(Code::kNotFound, m); }
    static Status IOError(const std::string& m) { return Status(Code::kIOError, m); }
    static Status Invalid(const std::string& m) { return Status(Code::kInvalidArgument, m); }
    static Status Corruption(const std::string& m) { return Status(Code::kCorruption, m); }

    bool ok() const { return code_ == Code::kOk; }
    bool IsNotFound() const { return code_ == Code::kNotFound; }
    Code code() const { return code_; }
    const std::string& message() const { return msg_; }

private:
    // ★ 移动语义在这里第一次出现：std::move(m) 把外部传进来的 string 的
    //   堆内存"接管"过来，而不是再拷贝一份。参数是 const& 不能直接搬，
    //   所以这里加了 std::move —— 对一个 const 对象 move，实际仍然会拷贝。
    //   下一版会把它改成按值传 std::string m，再 move，那样才真正省一次分配。
    Status(Code c, std::string m) : code_(c), msg_(std::move(m)) {}

    Code code_ = Code::kOk;
    std::string msg_;
};

}  // namespace kvdb
