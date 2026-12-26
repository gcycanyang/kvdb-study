# kvdb

用 C++17 从零实现的轻量 KV 存储引擎：**内存索引 + WAL（预写日志）+ 崩溃恢复**。
下一阶段会让 Python AI Agent 通过命令行工具把 kvdb 当作持久记忆层。

> 这是一个"从零写、每一步都能讲清楚为什么"的学习型项目。代码量不大，但每个设计决策都有记录，见文末「学习记录」。

## 功能

- `Put / Get / Erase`：key/value 用 `Slice` 零拷贝传参，返回 `Status` 错误码而不是 `bool`
- **WAL**：每次写操作先追加日志再改内存，格式 `op \t key \t value \n`
- **Recover**：启动时逐行读 WAL、切分、重放进内存，构造 `KVStore` 时自动执行
- **崩溃安全**：每条写操作 `fflush` 落盘。进程被 `TerminateProcess` 强杀后重启，已确认的写操作全部恢复（实测 100/100）
- **残缺尾行处理**：启动时若 WAL 最后一行没有换行（写到一半被杀），停止重放并把半截从文件中截掉，防止下一条记录与之粘连
- **任意长度记录**：恢复时把分段读入的内容拼成完整记录再解析，value 不受 512 字节缓冲的限制（实测 600 字节 value 正常恢复）
- **`Scan()`**：返回全部 key（只读遍历内存索引，不写 WAL、不排序）
- `FileHandle`：RAII 管理 `FILE*`，禁止拷贝、支持移动
- 纯内存模式：WAL 路径传空字符串即可关闭日志
- **单线程**：当前版本按单线程访问设计，`KVStore` 内没有锁，不支持多线程并发读写

## 架构

```
              Put / Get / Erase
  调用方 ────────────────────────▶ KVStore
                                    │
                    ┌───────────────┼────────────────┐
                    ▼               ▼                ▼
              AppendWal       unordered_map      Recover()
              写 WAL 文件       内存索引          (启动时)
                    │                                │
                    ▼                                ▼
          data/kvdb.wal  ◀────── 逐行读、切分 ────────┘
          P \t key \t value \n
          D \t key \t \n
```

写路径顺序：**校验 → 写日志 → 改内存**。`Erase` 多一步"先查 key 是否存在"，不存在直接返回，不写日志。

## 目录结构

```
kvdb/
├── include/kvdb/          # slice.h / status.h / file_handle.h / kv_store.h
├── src/
│   ├── kv_store.cpp       # KVStore：Put / Get / Erase + AppendWal
│   ├── main.cpp           # kvdb_demo：验收程序
│   ├── demo_size.cpp      # 拷贝成本实验（string vs Slice）
│   ├── w1_count_char.cpp  # C++ 基础四件套
│   ├── w2_pointer.cpp     # 指针实验：地址、算术、悬垂
│   ├── w3_recover_step1.cpp   # Recover 第一步：逐行读 WAL
│   ├── w3_recover_step2.cpp   # Recover 第二步：切分并重放进 map
│   ├── w4_crash_write.cpp     # 崩溃测试：写 100 条后 TerminateProcess 强杀
│   ├── w4_crash_verify.cpp    # 崩溃测试：重启，数恢复了几个 key（可传 WAL 路径）
│   ├── w4_torn_make.cpp       # 残缺尾行：造一个最后一行没有换行的 WAL
│   ├── w4_torn_append.cpp     # 残缺尾行：启动后追加一条记录，验证不粘连
│   ├── w4_recover_rewrite.cpp # 练习：闭卷重写独立版 Recover
│   ├── w5_scan_test.cpp       # Scan 验收：恢复 100 个 key / 空库 / 增删后
│   └── w6_bench.cpp           # 基准：Put / Get 吞吐、恢复耗时、WAL 大小
├── bench/                 # sizeof / 位运算小实验
├── data/                  # WAL 文件（运行时生成，不入库）
├── CMakeLists.txt
├── PROGRESS.md            # 76 天计划与进度
└── W1-复习卡.md / W3-函数速查.md / W3-复习卡.md   # 学习记录
```

## 构建与运行

依赖：CMake ≥ 3.20、支持 C++17 的编译器（Windows 上用 MSVC 2022，开发环境为 CLion）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/kvdb_demo        # 在项目根目录运行，WAL 写到 data/kvdb.wal
```

Windows 命令行需先加载 VS 环境：
`"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"`

代码依赖 Windows 的 `<io.h>`（`_chsize_s` / `_filelength`），目前只在 Windows / MSVC 2022 上构建和实测过，未验证其他平台。

## 验证

`kvdb_demo` 输出（节选）：

```
put name                      -> OK
put focus                     -> OK
put city                      -> OK
get nobody (should miss)      -> FAIL : key not found
erase city                    -> OK
erase city again (should miss)-> FAIL : key not found
```

`w3_recover_step2` 对一份 30 行的 WAL 重放，得到 `map size = 2`：6 组重复记录坍缩为同一结果，说明重放是幂等的。

已修复并通过 12 项检查验证的两个 bug：

- WAL 开启但文件打不开时，`Put` 静默返回 OK → 现在返回 `IOError("wal open failed")`
- `Erase` 先写日志再查 key，对不存在的 key 也留下一条 D 记录 → 现在先查再写，WAL 中不再出现假删除

崩溃测试（`w4_crash_write` 写 100 条后用 `TerminateProcess` 强杀，`w4_crash_verify` 重启恢复）：

| 条件 | `Put` 返回 OK | WAL 文件大小 | 恢复的 key |
|---|---|---|---|
| 修复前（无 `fflush`） | 100 / 100 | 0 字节 | 0 |
| 修复后（每条写完 `fflush`） | 100 / 100 | 1180 字节 | 100 |

修复前的结果说明 `fwrite` 只写入了 stdio 缓冲区，进程被杀即丢失；加上 `fflush` 后，"返回 OK"才成为真实承诺。断电级防护（`_commit` / `fsync`）尚未加入。

残缺尾行测试（`w4_torn_make` 造出无换行的尾行 `P\tk7`，`w4_torn_append` 启动后追加 `k8`，再重启验证）：

| 条件 | 重启后的结果 |
|---|---|
| 修复前 | 尾行被当成 `k7 = ""` 接受，凭空多出一个 key |
| 只跳过、不截断 | `k8` 粘连到坏行上：`k8` 丢失，出现假 key `k7P = "k8"` |
| 跳过 + 截断（当前） | 文件干净，`k1`、`k2`、`k8` 正常恢复 |

## 性能数字（本机实测，MSVC Release）

| 指标 | 数值 |
|---|---|
| `sizeof(std::string)` / `sizeof(Slice)` | 32 B / 16 B |
| 拷贝 200 字符的 string / Slice | 27.68 ns / 0.22 ns（**123.9 倍**） |

这也是接口用 `Slice` 传参的原因：避免为了传参而多拷贝一次字符串。

A6 基准（`w6_bench`，Release，单进程，key / value 形如 `k123` / `v123`，每条写完 `fflush`）：

| 指标 | N = 10,000 | N = 100,000 |
|---|---|---|
| Put 吞吐 | 189,106 次/秒 | 218,266 次/秒 |
| Get 吞吐 | 11,506,156 次/秒 | 10,707,326 次/秒 |
| Recover 耗时（含打开文件） | 3.86 ms | 32.65 ms |
| WAL 文件大小 | 137,780 B | 1,577,780 B |

- Put 每次约 5 µs，主要是 6 次 `fwrite` + 1 次 `fflush` 的开销；Get 每次约 90–100 ns，是纯内存哈希查找。
- 恢复耗时与记录数基本成正比（约 0.33 µs/条）。
- WAL 大小可由格式精确算出：`N × 4 + Σlen(key) + Σlen(value)`，与实测逐字节一致。
- 每条 `fflush` 的代价：用去掉 `fflush` 的临时副本对比，Put 从约 17–22 万次/秒升到约 109–128 万次/秒，即崩溃安全让写入吞吐降到约 1/6（副本只用于实验，不进代码库）。
- 恢复耗时有噪声：首次打开刚写完的文件偶尔多出约 10 ms（时有时无，原因未确认，怀疑杀毒软件扫描），同一进程内第二次打开不受影响；正式口径取"10 万条约 30 ms"这个量级。

## 路线图

- [x] A1–A3：读 WAL、重放进 map、修 `Erase` 顺序（2026-12-15）
- [x] A4-1 / A4-2：`Recover` 接入构造函数；崩溃测试 + `fflush`（2026-12-16）
- [x] A4-3：残缺尾行识别 + 截断（2026-12-17）；断电级 `_commit` 只讲概念，未实现
- [x] A4-4：超长记录——分段读入后拼接成完整记录再解析（2026-12-17）
- [x] A5：`Scan()`（2026-12-18）
- [x] A6：QPS / 恢复耗时 / WAL 大小三个数字（2026-12-19，见「性能数字」）
- [ ] B：`kvcli` 命令行 + Python Agent 把记忆存进 kvdb
- [ ] C：README 完善、3 分钟 demo、设计决策清单

详细计划见 [PROGRESS.md](PROGRESS.md)。

## 学习记录

| 文档 | 内容 |
|---|---|
| [W1-复习卡.md](W1-复习卡.md) | `count_char` / `starts_with` / `max_of` / `sum_of`，六个坑 |
| [W3-函数速查.md](W3-函数速查.md) | `fopen` / `fgets` / `strtok` / `map` 等函数逐个拆解，`feof` 坑 |
| [W3-复习卡.md](W3-复习卡.md) | WAL 重放、操作顺序规则、五个知识点、自测题 |
| [W4-复习卡.md](W4-复习卡.md) | `kv_store.cpp` 结构问答、三种死法、`fflush` 实验、残缺尾行、自测 14 题 |
| [W5-复习卡.md](W5-复习卡.md) | `Recover` 闭卷重写易错表、三岔路口、`Scan`、A6 三个数字与测量方法、矩阵置零、自测 14 题 |
| [设计决策表.md](设计决策表.md) | 每个设计选择：为什么、代价、证据（面试被追问时按这张答） |
| [问答总集.md](问答总集.md) | 12/15–12/25 全部设计题 / 预测题 / 模拟面试题：20 组 62 题，原题、你当时的回答、批改与正解（错题带 ❌） |
| [基础速查.md](基础速查.md) | 第 1 周小测订正卷（1.5/10）、复杂度速查表、数据结构速记、408 四科核心、错题索引 |
