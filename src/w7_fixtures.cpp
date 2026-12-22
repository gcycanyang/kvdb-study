// 新格式夹具：torn / torn_cut / long / badmid 的生成 + 核对
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "kvdb/kv_store.h"

using namespace kvdb;

static int fails = 0;

static void check(const char* name, bool ok) {
    std::printf("%-44s %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok) ++fails;
}

static std::vector<unsigned char> read_all(const char* path) {
    std::vector<unsigned char> out;
    FILE* fp = std::fopen(path, "rb");
    if (!fp) return out;
    unsigned char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), fp)) > 0)
        out.insert(out.end(), buf, buf + n);
    std::fclose(fp);
    return out;
}

static void write_all(const char* path, const std::vector<unsigned char>& data) {
    FILE* fp = std::fopen(path, "wb");
    if (!fp) return;
    std::fwrite(data.data(), 1, data.size(), fp);
    std::fclose(fp);
}

int main() {
    // 1) torn.wal：两条完整 + 第 3 条砍剩 10 字节（8 字节头 + 2 字节 payload）
    std::remove("data/torn.wal");
    {
        KVStore db("data/torn.wal");
        db.Put("k1", "v1");
        db.Put("k2", "v2");
        db.Put("k7", "v7");
    }
    {
        auto b = read_all("data/torn.wal");
        check("torn written 67 bytes", b.size() == 67);
        b.resize(56);
        write_all("data/torn.wal", b);
    }

    // 2) torn_cut.wal：两条完整的（= torn 被 Recover 截断后的样子）
    std::remove("data/torn_cut.wal");
    {
        KVStore db("data/torn_cut.wal");
        db.Put("k1", "v1");
        db.Put("k2", "v2");
    }

    // 3) long.wal：600 字节的 value
    std::remove("data/long.wal");
    {
        KVStore db("data/long.wal");
        db.Put("long1", std::string(600, 'x'));
    }

    // 4) badmid.wal：三条记录，第 2 条的 payload 翻一个 bit
    std::remove("data/badmid.wal");
    {
        KVStore db("data/badmid.wal");
        db.Put("k1", "v1");
        db.Put("k2", "v2");
        db.Put("k3", "v3");
    }
    {
        auto b = read_all("data/badmid.wal");
        b[40] ^= 0xFF;
        write_all("data/badmid.wal", b);
    }

    // ---------- 核对 ----------
    {
        KVStore db("data/torn.wal");
        check("torn: size == 2", db.size() == 2);
        check("torn: truncated to 46", read_all("data/torn.wal").size() == 46);
    }
    {
        KVStore db("data/torn_cut.wal");
        std::string v;
        check("torn_cut: size == 2", db.size() == 2);
        check("torn_cut: k2 == v2", db.Get("k2", &v).ok() && v == "v2");
    }
    {
        KVStore db("data/long.wal");
        std::string v;
        check("long: size == 1", db.size() == 1);
        check("long: 600-byte value", db.Get("long1", &v).ok() && v.size() == 600);
    }
    {
        KVStore db("data/badmid.wal");
        std::string v;
        check("badmid: Corruption", db.Get("k1", &v).code() == Code::kCorruption);
    }

    std::printf("\n%s (%d failed)\n", fails == 0 ? "ALL PASS" : "SOME FAILED", fails);
    return fails == 0 ? 0 : 1;
}
