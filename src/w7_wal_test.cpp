#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "kvdb/crc32.h"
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

static long long file_size(const char* path) {
    return (long long)read_all(path).size();
}

// T1: 一条 Put("a","b") 的字节长什么样
static void test_layout() {
    std::remove("data/w7_layout.wal");
    {
        KVStore db("data/w7_layout.wal");
        check("T1 Put(a,b) ok", db.Put("a", "b").ok());
    }
    auto b = read_all("data/w7_layout.wal");
    check("T1 file size == 23", b.size() == 23);
    if (b.size() != 23) return;

    check("T1 magic == KVW1", std::memcmp(b.data(), "KVW1", 4) == 0);
    uint32_t len = 0, crc = 0;
    std::memcpy(&len, b.data() + 4, 4);
    std::memcpy(&crc, b.data() + 8, 4);
    check("T1 length == 11", len == 11);

    const unsigned char expect[11] = {'P', 1, 0, 0, 0, 'a', 1, 0, 0, 0, 'b'};
    check("T1 payload bytes", std::memcmp(b.data() + 12, expect, 11) == 0);
    check("T1 crc == Crc32(payload)", crc == Crc32(b.data() + 12, len));
}

// T2: 写三条删一条，重开后还在
static void test_roundtrip() {
    std::remove("data/w7_round.wal");
    {
        KVStore db("data/w7_round.wal");
        db.Put("k1", "v1");
        db.Put("k2", "v2");
        db.Put("k1", "v1b");
        db.Erase("k2");
    }
    KVStore db("data/w7_round.wal");
    std::string v;
    check("T2 size == 1", db.size() == 1);
    check("T2 k1 == v1b", db.Get("k1", &v).ok() && v == "v1b");
    check("T2 k2 not found", db.Get("k2", &v).IsNotFound());
}

// T3: 魔数不对
static void test_bad_magic() {
    write_all("data/w7_badmagic.wal", {'X','X','X','X',1,2,3,4,5,6,7,8});
    KVStore db("data/w7_badmagic.wal");
    std::string v;
    check("T3 bad magic -> Corruption", db.Get("k1", &v).code() == Code::kCorruption);
}

// T4: length == 0
static void test_bad_length() {
    auto b = read_all("data/w7_round.wal");
    uint32_t zero = 0;
    std::memcpy(b.data() + 4, &zero, 4);
    write_all("data/w7_badlen.wal", b);
    KVStore db("data/w7_badlen.wal");
    std::string v;
    check("T4 length==0 -> Corruption", db.Get("k1", &v).code() == Code::kCorruption);
}

// T5: payload 里翻一个 bit，CRC 对不上
static void test_crc_mismatch() {
    auto b = read_all("data/w7_round.wal");
    b[13] ^= 0xFF;
    write_all("data/w7_crc.wal", b);
    KVStore db("data/w7_crc.wal");
    std::string v;
    check("T5 crc mismatch -> Corruption", db.Get("k1", &v).code() == Code::kCorruption);
}

// T6: 最后一条记录被砍掉 5 字节 → 前缀恢复 + 截断
static void test_torn_payload() {
    auto b = read_all("data/w7_round.wal");
    b.resize(b.size() - 5);
    write_all("data/w7_torn_payload.wal", b);
    {
        KVStore db("data/w7_torn_payload.wal");
        std::string v;
        check("T6 torn payload: size == 2", db.size() == 2);
        check("T6 torn payload: k2 == v2", db.Get("k2", &v).ok() && v == "v2");
        check("T6 torn payload: file truncated to 68", file_size("data/w7_torn_payload.wal") == 68);
    }
    {
        KVStore db("data/w7_torn_payload.wal");
        db.Put("k3", "v3");
    }
    KVStore db("data/w7_torn_payload.wal");
    check("T6 after Put + reopen: size == 3", db.size() == 3);
}

// T7: 只剩 3 个字节的头 → 不算错，截掉
static void test_torn_header() {
    auto b = read_all("data/w7_round.wal");
    b.resize(28);
    write_all("data/w7_torn_header.wal", b);
    KVStore db("data/w7_torn_header.wal");
    check("T7 torn header: size == 1", db.size() == 1);
    check("T7 torn header: truncated to 25", file_size("data/w7_torn_header.wal") == 25);
}

// T8: length 是个天文数字
static void test_huge_length() {
    auto b = read_all("data/w7_round.wal");
    uint32_t big = 0xFFFFFFFFu;
    std::memcpy(b.data() + 4, &big, 4);
    write_all("data/w7_biglen.wal", b);
    KVStore db("data/w7_biglen.wal");
    std::string v;
    check("T8 length 0xFFFFFFFF -> Corruption", db.Get("k1", &v).code() == Code::kCorruption);
}

int main() {
    test_layout();
    test_roundtrip();
    test_bad_magic();
    test_bad_length();
    test_crc_mismatch();
    test_torn_payload();
    test_torn_header();
    test_huge_length();

    std::printf("\n%s (%d failed)\n", fails == 0 ? "ALL PASS" : "SOME FAILED", fails);
    return fails == 0 ? 0 : 1;
}
