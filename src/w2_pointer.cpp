#include <iostream>
#include <string>

// 写法一：下标
int count_by_index(const char* p, size_t n, char c) {
    int cnt = 0;
    for (size_t i = 0; i < n; ++i) {
        if (p[i] == c) ++cnt;
    }
    return cnt;
}

// 写法二：指针自己往前走
int count_by_pointer(const char* p, size_t n, char c) {
    int cnt = 0;
    const char* end = p + n;    // 指针 + 整数 = 往后挪 n 个字节
    while (p < end) {           // 两个指针比较：谁在前面
        if (*p == c) ++cnt;     // 解引用当前位置的字符
        ++p;                    // 指针往后挪一个字节
    }
    return cnt;
}

int main() {
    std::string s = "hello world";

    std::cout << "index   = " << count_by_index(s.data(), s.size(), 'l') << std::endl;
    std::cout << "pointer = " << count_by_pointer(s.data(), s.size(), 'l') << std::endl;

    // 证明 p[i] 就是 *(p+i)
    const char* p = s.data();
    std::cout << "p[3]     = " << p[3] << std::endl;
    std::cout << "*(p+3)   = " << *(p + 3) << std::endl;

    return 0;
}
