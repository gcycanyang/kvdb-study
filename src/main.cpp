// kvdb_demo：今天的验收程序。
// 它要证明四件事：
//   1) 项目能编译、能跑
//   2) put / get / erase 走通
//   3) WAL 文件真的被写出来了，而且内容可读
//   4) RAII 生效：进程退出时文件句柄自动关闭（不用手写 close）
#include <cstdio>
#include <string>

#include "kvdb/kv_store.h"

using namespace kvdb;

static void Show(const Status& s, const char* what) {
    std::printf("  %-28s -> %s%s%s\n", what,
                s.ok() ? "OK" : "FAIL",
                s.ok() ? "" : " : ",
                s.ok() ? "" : s.message().c_str());
}

int main() {
    const char* kWalPath = "data/kvdb.wal";

    std::printf("=== kvdb demo (day 1: 内存 map + WAL) ===\n\n");

    {
        KVStore db(kWalPath);
        std::printf("启动后从 WAL 恢复：map size = %zu\n\n", db.size());

        std::printf("启动后从WAL回复：map size = %zu\n\n",db.size());

        std::printf("[写] 三个 key\n");
        Show(db.Put("name", "gu junyi"), "put name");
        Show(db.Put("focus", "gpu/cuda -> kv storage"), "put focus");
        Show(db.Put("city", "xinxiang"), "put city");
        std::printf("  map size = %zu, wal = %llu bytes\n\n", db.size(),
                    (unsigned long long)db.wal_bytes());

        std::printf("[读] 命中与未命中\n");
        std::string v;
        Status s = db.Get("name", &v);
        Show(s, "get name");
        if (s.ok()) std::printf("  value = \"%s\"\n", v.c_str());

        s = db.Get("focus", &v);
        Show(s, "get focus");
        if (s.ok()) std::printf("  value = \"%s\"\n", v.c_str());

        Show(db.Get("nobody", &v), "get nobody (should miss)");
        std::printf("\n");

        std::printf("[删]\n");
        Show(db.Erase("city"), "erase city");
        Show(db.Get("city", &v), "get city (should miss)");
        Show(db.Erase("city"), "erase city again (should miss)");
        std::printf("  map size = %zu\n\n", db.size());

        // 空 key 会被拒绝 —— 这是 Status::Invalid 的演示
        Show(db.Put("", "x"), "put empty key (should reject)");

        // ---- Slice::Count 验证：数一数字符出现几次 ----
        std::printf("\n[Slice] 统计字符\n");
        Slice word("banana");
        std::printf("  banana 里 'a' 的个数 = %zu\n", word.Count('a'));
        std::printf("  banana 里 'n' 的个数 = %zu\n", word.Count('n'));
        std::printf("  banana 里 'z' 的个数 = %zu\n", word.Count('z'));
    }   // <- 这里 db 析构，FileHandle 析构，fclose 自动完成

    std::printf("\n[RAII] 离开作用域，句柄已自动关闭（没有手写 close）\n");

    // 证明 WAL 真的落盘了：直接把文件内容打出来
    std::printf("\n[WAL] %s 的内容：\n", kWalPath);
    if (FILE* fp = std::fopen(kWalPath, "rb")) {
        char buf[512];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0) {
            std::fwrite(buf, 1, n, stdout);
        }
        std::fclose(fp);
    } else {
        std::printf("  (打不开，说明 WAL 没写成功)\n");
    }

    std::printf("\ndone.\n");
    return 0;
}
