// demo_size.cpp —— 证明"拷贝"到底花多少钱
//
// 三个实验，各做 100 万次：
//   ① 拷贝短字符串（5 个字符，塞在 std::string 自己的 16 字节小包里，不去仓库）
//   ② 拷贝长字符串（200 个字符，小包装不下，必须去仓库租柜子）
//   ③ 拷贝 Slice（只抄门牌号，永远 16 字节）
//
// 结论会告诉你：为什么这个项目里所有 key/value 都用 Slice 传。

#include <chrono>    // steady_clock：高精度计时器
#include <cstdio>    // printf
#include <string>    // std::string

#include "kvdb/slice.h"

int main() {
    const int N = 1000000;   // 100 万次

    // volatile 的作用：告诉编译器"这个变量随时可能被外部改变，别优化掉它"。
    // 不加的话，编译器看你循环 100 万次只为了加一个值，可能直接把整个循环删了。
    volatile long sink = 0;

    // ---------------- 实验 ① 短字符串 ----------------
    std::string short_s = "hello";            // 5 个字符，会在小包里

    auto t0 = std::chrono::steady_clock::now();   // 开始计时
    for (int i = 0; i < N; ++i) {
        std::string copy = short_s;           // ← 拷贝构造
        sink += static_cast<long>(copy.size());   // 用一下，防止被优化
    }
    auto t1 = std::chrono::steady_clock::now();   // 结束计时

    // duration<double, nano> = 把时间差换算成"纳秒"，存成 double
    double short_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / N;

    // ---------------- 实验 ② 长字符串 ----------------
    std::string long_s(200, 'x');             // 200 个 'x'，小包装不下

    t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) {
        std::string copy = long_s;
        sink += static_cast<long>(copy.size());
    }
    t1 = std::chrono::steady_clock::now();
    double long_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / N;

    // ---------------- 实验 ③ Slice ----------------
    // Slice 从 long_s 构造：只记门牌号和长度，不碰那 200 个字符
    kvdb::Slice sl(long_s);

    t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) {
        kvdb::Slice copy = sl;                // ← 拷贝 16 字节
        sink += static_cast<long>(copy.size());
    }
    t1 = std::chrono::steady_clock::now();
    double slice_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / N;

    // ---------------- 报告 ----------------
    std::printf("sizeof(std::string) = %zu 字节\n", sizeof(std::string));
    std::printf("sizeof(kvdb::Slice) = %zu 字节\n\n", sizeof(kvdb::Slice));

    std::printf("%-26s %8.2f ns/次\n", "① 短字符串(5 字符) 拷贝", short_ns);
    std::printf("%-26s %8.2f ns/次\n", "② 长字符串(200 字符) 拷贝", long_ns);
    std::printf("%-26s %8.2f ns/次\n", "③ Slice 拷贝", slice_ns);

    std::printf("\n② ÷ ③ = %.1f 倍\n", long_ns / slice_ns);
    std::printf("(sink=%ld，仅用于防止优化)\n", sink);
    return 0;
}
