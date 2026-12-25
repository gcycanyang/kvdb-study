# kvdb + Agent · 76 天计划（每天最多 8 小时，核心 304 小时）

> 起点 2026-12-15，简历冻结 2027-02-28
> **总量：76 天 × 4 小时核心 = 304 小时**（每天最多 8 小时；课堂自学另计，见《课堂自学清单.md》）
> 只有一个项目，砍掉了其他一切

---

## 总账

| 项 | 数字 |
|---|---|
| 剩余天数 | 76 |
| 每天投入 | 最多 8 小时（含专业课 / LeetCode，项目约 5h） |
| 总预算 | 304 小时 |
| 交付物 | **1 个项目**（不是 2 个） |

**核心计划 304 小时是底线，不随意扩张。多开一条线就都做不完。**

---

## 四个阶段

| 阶段 | 日期 | 天 | 小时 | 目标 |
|---|---|---|---|---|
| A | 12/15–12/28 | 14 | 56 | kvdb 收尾：能恢复、有数字 |
| B | 12/29–1/18 | 21 | 84 | Agent 接上 kvdb（子进程方式） |
| C | 1/19–2/8 | 21 | 84 | 量化 + README + demo |
| D | 2/9–2/28 | 20 | 80 | 简历 + 八股 30 题 + 开投 |

---

## A 阶段 · kvdb 收尾（56 小时）

| # | 任务 | 预估 | 完成 |
|---|---|---|---|
| A1 | `Recover()`：读 WAL，先只打印每行 | 4h | ☑ 12/15 |
| A2 | `Recover()`：按 `\t` 切分，`P` 放进去、`D` 删掉 | 8h | ☑ 12/15 |
| A3 | 修 `Erase` 顺序（先查存在，再写日志） | 3h | ☑ 12/15 |
| A4 | 崩溃测试：写到一半强杀，重启看能否恢复 | 12h | ☑ 12/17 进程崩溃（`fflush`）+ 残缺尾行（跳过并截断）；`_commit` 只讲概念 |
| A4-4 | 超长记录：value 超过 511 字节时 `fgets` 读半截，`Recover` 会停下导致后面的记录全部丢失（12/17 实测：3 条 → 重启 0 条）。改为把整行拼进 `std::string` 再解析 | 1h | ☑ 12/17 修复后 600 字节 value 重启恢复 3 条；残缺尾行、崩溃测试回归通过 |
| A5 | 加 `Scan()`：遍历所有 key | 6h | ☑ 12/18 声明在 `kv_store.h` public 区，实现遍历 `map_` 取 `kv.first`，`const` 只读、不写 WAL、不排序；`w5_scan_test` 三条验收通过（crash.wal 100 / 空库 0 / Put 两条删一条剩 `a`） |
| A6 | 三个数字：QPS、恢复耗时、WAL 文件大小 | 10h | ☑ 12/19 `w6_bench`：Put ≈ 19–22 万次/秒（每次 fflush），Get ≈ 1,000–1,150 万次/秒，恢复 10 万条 ≈ 33 ms，WAL 10 万条 = 1,577,780 B 与公式逐字节一致；顺手修了 `wal_bytes()` 重启后为 0 |
| A6b | fail closed 两处：① 打开或 Recover 失败时不以空库启动（加 `status_` 成员，Put/Get/Erase 返回错误）；② WAL 写入出错后置 `wal_failed_`，拒绝后续写入；顺手 `long good` 改 `long long` | 2h | ☑ 12/21 完成：`status_` 两处置位（构造 wal 打不开 → `wal open failed`；Recover 的 reader 打不开 → `recover open failed`），Put/Get/Erase 开头 `if (!status_.ok()) return status_;`；`wal_failed_` 在短写/fflush 失败两个 `return` 前置位，AppendWal 开头检查；`long good` → `long long`。`w7_a6b_test` 通过：坏路径 Put/Get/Erase 全部 code=2 `wal open failed`、`v` 不变，正常库照常；ACL 只拒读数据模拟 reader 失败 → `recover open failed` |
| A7 | WAL 记录加 CRC32 + 长度前缀：恢复时中间损坏返回 Corruption 而不是静默跳过；旧格式夹具重新生成或按版本字节兼容 | 13h | ☑ 12/22 完成（12/21 设计 + CRC32；12/22 改写 + 夹具 + 测试）。**写**：一条记录 = `[length u32][crc32 u32][payload]` 拼进同一个 `vector<char>`、一次 `fwrite`（header 与 payload 同生共死）；空文件首次写先补 `KVW1` 魔数（`_filelengthi64 == 0` 判断）；payload > 64MB → Invalid。**读**：空文件 → 空库；魔数不对 / length == 0 或 > 64MB / CRC 不符 / 解析越界 → Corruption；剩余 < 8 或 < 8+length → 残缺尾 break、截断到 good（good 从 4 起，`wal_bytes_` 含魔数）；`status_` 非 OK 后 Put/Get/Erase 全被挡。**验证**：`w7_wal_test` 19 PASS（布局 23B / length 11 / CRC、roundtrip、bad magic、length 0、0xFFFFFFFF、crc mismatch、torn payload 截 68、torn header 截 25、截断后还能追加）；`w7_fixtures` 8 PASS（torn 67→56→46、torn_cut 46、long 626、badmid Corruption）；`w4_crash_write` 强杀 → `w4_crash_verify` 100、`w5_scan_test` 100（crash.wal 2484B）、`w4_torn_append` 3。新格式 `w6_bench`：Put 11–18 万/s、Get 1100–1950 万/s、Recover 10 万 ≈ 28 ms、WAL 10 万 = 2,877,784 B。教训：改 `kv_store.cpp` 后所有 target 都要重链接（老 exe 不会自己更新）|

**A 阶段验收**：跑 1000 次 Put，强杀进程，重启后 1000 条数据一条不少。

---

## B 阶段 · 合并成项目（84 小时）

**关键决定：不写 pybind11，写 30 行命令行。**

| # | 任务 | 预估 | 完成 |
|---|---|---|---|
| B1a | `kvcli.exe` 薄切片：`put` / `get`；退出码 0 成功 1 失败；stdout 只放结果、stderr 放错误 | 4h | ☑ 12/24 完成（commit 4ac981c）：手敲 `src/kvcli.cpp`（`argc<2` 打 usage；`strcmp(argv[1],"put")` 校验 `argc==4` → `KVStore db("data/kvcli.wal")` → `Put(argv[2],argv[3])`；`get` 校验 `argc==3` → `Get` → `printf("%s\n")`；失败 `fprintf(stderr,...)` + `return 1`；unknown command）+ CMakeLists 加 `add_executable(kvcli src/kvcli.cpp)` / `target_link_libraries(kvcli PRIVATE kvdb_core)`。cmd 重定向验证：`get nope` stdout 0 字节、stderr 有内容；`data/kvcli.wal` = 32 字节（4+17+4+7） |
| B1a-L | Linux 云主机编译运行：`#ifdef _WIN32` 分支，`_chsize_s` → `ftruncate`、`_filelength` → `seek`/`tell`，g++ 构建并跑通 crash / torn / long / badmid / torn_cut 五个夹具 | 3h | ☑ 12/24 完成（云主机 `/home/user/kvdb`，g++ 11.4 + cmake 3.22）。**4 处移植**：`kv_store.cpp` 加 `FileSize(FILE*)` / `TruncateFile(FILE*, long long)` 两个 helper（`#ifdef _WIN32` 走 `_filelengthi64`/`_chsize_s`，`#else` 走 `fseeko`+`ftello` + `ftruncate(fileno(fp), size)`，头文件 `<unistd.h>`），Recover 两处 + AppendWal 一处改调 helper；`w6_bench.cpp` 的 `_filelength` 同样 seek/tell；`w4_crash_write.cpp` Linux 用 `std::_Exit(1)`（`_Exit` 不刷 stdio 缓冲）；CMake 用 `if(WIN32)` 包住 `w4_newrecover_rewrite`（用了 `<io.h>`/`_chsize_s`，Linux 编不过）。**验证**：`w7_wal_test` 19 PASS、`w7_fixtures` 8 PASS、`w4_crash_write` exit=1 → `w4_crash_verify` 100 keys → `w5_scan_test` 100 → `w4_torn_append` 3；改动回填 Windows 后 MSVC 全 target 重链，`w7_wal_test` 19 PASS、`w6_bench` 267784/2877784 不变。commit 684a551 |
| B2a | Python `subprocess` 最小调用：中文、空格、换行 value；按 UTF-8 解码（Windows 控制台默认 GBK，已踩过坑） | 3h | ☑ 12/24 完成（commit a509b83）：`py/b2a_try.py`（`subprocess.run([EXE,*args], capture_output=True, text=True, encoding="utf-8", cwd=r"D:\kvdb")`）。踩坑：① PyCharm 的 cwd 是 `D:\kvdb\py` → 相对路径 `data/kvcli.wal` 打不开 → 报 `wal open failed`；② `get city` 抛 `UnicodeDecodeError: 0xd0`（GBK“新”首字节）：Python Unicode → CreateProcessW UTF-16 → MSVC `main(int,char**)` 转成 ANSI(GBK) → WAL 里存 GBK → kvcli 加 `AnsiToUtf8()`（`MultiByteToWideChar(CP_ACP)` → `WideCharToMultiByte(CP_UTF8)` → `pop_back()` 去尾 NUL）+ main 开头 `argbuf` 转完再 `argv[i]=argbuf[i].data()`，之后代码不动。验证：`gujunyi` / `新乡` / `hello world` / `line1\nline2` 全通 |
| B1b | `kvcli` 补齐：`del` / `scan` | 4h | ☑ 12/25 完成（commit `03f53ab`，本地未 push）：`src/kvcli.cpp` 71 → 96 行，加 `del`（`argc!=3` → `usage kvcli del <key>`；`Erase` 失败 `del failed:key not found` 走 stderr + exit 1；成功 exit 0 无输出）与 `scan`（`argc!=2` → `usage kvcli scan`；`Scan()` 逐行 `printf` 裸 key，空库 0 行 exit 0；无 Status，WAL 打不开时静默 0 行）。测试：scan 列 7 键、`scan extra`/`del` 少参 usage exit 1、`del no-such-key-xyz` 报错 exit 1、put→get→del→get→scan 消失、`get sp` 回归 |
| B2b | Python 端封装：按退出码判断成败，错误信息读 stderr；**key/value 在 Python 边界 Base64 编码**（防 `\t` / `\n` 破坏 WAL 分隔，12/19 外部审查核实） | 4h | ☑ 12/24 完成（commit b50c68a）：`py/kvclient.py` 39 行——`KvError(RuntimeError)`、`_b64/_unb64`（base64 + utf-8）、`_run(*args)`（`timeout=5`、`cwd=CWD`）、`put` 失败 `raise KvError(r.stderr.strip())`、`get` 退出码非 0 且 stderr 含 `key not found` → `None` 否则 raise、成功 `_unb64(r.stdout[:-1])`（切掉 kvcli 补的 `\n`，不能 strip）。`py/b2b_try.py` 实测：`get: 谷俊毅` / `missing: None` / `msg: '第一行\n第二行 有空格'` / `emoji: '🚀'` / `expected error: put failed:empty key` |
| B3 | 替换 `memory.log`：Agent 的记忆全走 kvdb | 10h | ☑ 12/25 完成：**B3-1** `py/kvclient.py` 补 `delete()` / `scan()`（scan 对裸 key 做 `_unb64` 失败 `try/except` 跳过）；新建 `D:\ai-agent\memory_store.py`（`mem:NNNNNN` 一条消息一个 key，value = JSON，传输层 Base64；`_keys()` 筛前缀按 int 排序，`append_message` 取最大序号 +1，`load_messages` 逐条 get）；`b3a_try.py` 跑两遍 count 3 → 6（含 `\t`/`\n` 原样回来）。**B3-2** `b3b_setup.py` 用 scan+delete 清掉 6 条测试键、把旧 `memory.log` 3 条 `split('\t')` 迁进 kvdb 并改名 `.bak`；`agent.py` 换用 `append_message` / `load_messages`、删 `read_data()`。验证：`load_messages()` 8 条（迁 3 + 新 1 user + 4 tool），`agent.py` 真调硅基 API 输出 206。踩坑：`import kvclient` 写在 `from memory_store import ...` 前（sys.path 还没插）、文件末尾 `print(run_agent(...))` 漏敲 → 静默 exit 0、`append_message('user','_',...)` 名字敲成下划线（拼 dialog 只看 role，不影响） |
| B4 | 三个 demo：记住偏好 / 重启还在 / 崩溃后恢复 | 20h | ☐ |
| B4b | LangGraph 复刻：用 StateGraph 重写同一个循环（同样的工具 + kvdb 记忆）。目的：JD 基本要求"熟悉至少一个主流 Agent 框架"能说真话 | 6h | ☐ |
| B4c | FastAPI：给 Agent 加 `/chat`、`/memory` 两个端点（3h 已在预算）；SSE 流式输出 +3h | 3h+3h | ☐ 12/20 定全做：SSE 的 3h 从 B6 扣；若 B 阶段延期，SSE 第一个砍 |
| B4d | 语义记忆检索：记忆 embedding 以 Base64 文本存入 kvdb；暴力余弦取 top-3 注入 prompt；N=100/1000/10000 检索耗时基准，写明 O(Nd)；**含 2h 小评测集（20 条，报告 recall@3）** | 15h | ☐ 12/20 定稿 |
| B5 | 上下文截断：只读最近 N 条 | 12h | ☐ |
| B6 | 缓冲 | 0h | ☐ 12/20：B4d 15h、Base64 1h、SSE 3h 从此扣，B 阶段无缓冲 |

**B 阶段验收**：跟 Agent 说"我叫谷俊毅"，关掉程序，第二天开新会话它还记得。

---

## C 阶段 · 让项目能讲（84 小时）

| # | 任务 | 预估 | 完成 |
|---|---|---|---|
| C1 | README：为什么做、架构图、WAL 写入时序图、恢复流程图、怎么跑 | 16h | ☐ |
| C2 | 性能数字补齐：每次工具调用的存储开销（A6 的三个数字够用，不追求更漂亮）；Get 查 Status 并核对 value、3 轮取中位数、README 写明口径（热缓存、含字符串构造成本、无组提交） | 6h | ☐ |
| C2b | 岗位分析 + 外部审查：对照 15–20 个真实 JD 校准 README 和简历用词 3h；请同学或社区做一次代码审查 2h；按反馈修 1h | 6h | ☐ |
| C3 | 3 分钟 demo 录屏 | 8h | ☐ |
| C4 | 把设计决策写成"为什么"清单（面试用） | 12h | ☐ |
| C5 | 缓冲：补测试（**逐字节截断法**：对有 N 条记录的 WAL，从 0 到文件长度逐字节截断，每次 Recover 核对"完整前缀全部恢复、残缺尾巴截掉"；写入层加故障注入点模拟短写。原"6 次 fwrite 后逐个强杀"作废：数据还在 stdio 缓冲区，6 个位置只有 2 种磁盘状态）、修边角 | 30h | ☐ 12/20：6h 借给 A7，仍是 C 阶段最大缓冲 |

**C 阶段验收**：给一个不懂的人讲 10 分钟，他能听懂你在做什么。

---

## D 阶段 · 换成 offer（80 小时）

| # | 任务 | 预估 | 完成 |
|---|---|---|---|
| D1 | 一页简历（只写这一个项目 + 三个数字）。规则：学历如实写"统招专升本"；筛 JD：本科及以上、不写"四年制"、≤500 人优先；收费的实习不投，经营范围以培训为主的公司不投 | 10h | ☐ |
| D2 | 八股 30 题：C++ 内存 / WAL / 一致性 / 并发 + Agent 部分（ReAct、tool calling、MCP 三种传输、记忆类型、上下文截断，用自己的项目当证据） | 30h | ☐ |
| D3 | 30 秒自我介绍 + 项目讲稿分四层：90 秒 / 5 分钟架构 / 15 分钟追问 / 40 分钟技术讨论 | 10h | ☐ |
| D4 | 开投（每天 5 家，记录在案）。12/20 定：以暑期实习为主（7–8 月可全职）；日常实习只投远程或每周 ≤3 天的 | 20h | ☐ |
| D5 | 面试复盘：每场写三条 | 10h | ☐ |

---

## 每周日 20 分钟：记一条

写到下面，**三个字段就够**：

```
## 第 N 周（日期）
写完：
卡住：
下周第一件事：
```

## 每周日 8 问（12/20 起，替代小时统计）

1. 本周能否闭卷写出至少一个核心函数？
2. 本周是否至少交付一个可运行的功能？
3. 本周是否独立定位并修复一个 Bug？
4. 本周能否不看资料讲清一个原理？
5. LeetCode 和专业课是否完成？
6. 本周是否因新技术擅自改主线？（答"否"才算合格）
7. 简历和 README 上的每个数字是否都带测量口径？
8. 本月是否拿到过一次真人反馈（学长、社区、面试官）？

### 第 1 周（12/15–12/20）

1. 是：闭卷重写 `Recover` 两遍（12/17、12/18）
2. 是：`Scan()`、`w6_bench` 三个数字、`wal_bytes()` 重启修复
3. 是：`wal_bytes()` 重启后为 0；`w6_bench` 首次运行全 0（工作目录 + 静默失败）
4. 部分：模拟面试 4 题，第 2 题「OK 承诺什么」答错后纠正，12/27 重测
5. 是：LeetCode 22 题（54、41、73、238、189、76、239、438、42、128、56、53、560、3、3884、15、11、283、49、209、167、1）；专业课：数据结构看完图、二叉树、链表、栈、队列
6. 否：三项变更均经周日议程决定，没有在学习时段改主线
7. 是：性能表标注单进程、Release、每条 fflush；12/20 补单线程与 Windows/MSVC
8. 否：12/19 的外部审查来自 AI，不算；C2b 安排社区代码审查

写完：A1–A6 全部。卡住：`Put` 返回 OK 的语义（已纠正）。下周第一件事：A6b 2h。

---

## 硬规则

1. **写代码的时段里不看招聘信息、不刷 AI 新闻。** 想看的排队到周日。
2. **每天必须打开 IDE。** 哪怕只写 20 行、只改一个 bug。
3. **一次只调一个变量。** 改三处再跑，出错不知道是谁。
4. **写完先想"什么输入会让它错"，那个用例第一个测。**
5. **卡住超过 40 分钟就求助**，别硬耗。耗掉的是当天项目的预算。
6. **计划冻结。** 核心功能 2/8 冻结；路线和小时数只在周日复盘时改。外部建议（视频、同龄人、其他 AI 的路线）先记进周日议程，不在学习时段讨论。

---

## 已砍掉（记录下来，防止反复后悔）

- ❌ 第二个项目（RAG 知识库 / Coding Agent）——其他 AI 两轮建议，拒绝理由：304 小时装不下，而且会是第三个浅项目。RAG 以八股 + 项目里的诚实表述覆盖（2026-12-17 定）
- ❌ C++ 重写整个 Agent（300+ 小时，装不下）
- ❌ CUDA 每周 2 小时防锈（省 20 小时）
- ❌ 数据结构 / 网络单独开线（在项目代码里补，D2 用面经题兜）
- ❌ 多方向浅尝（"八爪鱼没用"，你自己说的）

---

## 当前状态（2026-12-24）

**背景（简历用）**：统招全日制专升本，本科大三（2028 届）。已完成的 Java 项目《苍穹外卖》（Spring Boot / MySQL / Redis，在 Gitee）作为简历第二项，D2 时复习其八股。薪资基准：第一份 10–18k（杭/深），郑州底线 7k。

## 周日议程（2026-12-20）

辩论已结束（12/17–12/18 两轮外部交叉审查）。以后路线只靠三种反馈修正：招聘市场（周日 Boss直聘 15 分钟）、真人工程师（学长 / 社区审查）、实际投递（简历通过率、面试结果）。不再靠 AI 之间讨论。

1. ☑ 模拟面试：WAL 与 Recover，20 分钟。12/20 完成 4 题；第 2 题「OK 承诺什么」答错，已纠正：OK = fflush 成功，数据在内核页缓存；承诺进程崩溃可恢复，不承诺断电。
2. 定稿 B4d「基于自研 KVDB 的语义记忆检索」15h 上限，排在 B4c 之后：记忆 embedding 以 Base64 文本存入 kvdb（禁止二进制直接进 WAL，Recover 按 `\t` / `\n` 切分）；暴力余弦取 top-3 注入 prompt；基准测 N=100 / 1000 / 10000 检索耗时并写明 \(O(Nd)\)，N>1000 用合成向量只测耗时；到点只交付基础检索，不追求效果。**12/20 定稿：检索 13h + 2h 小评测集（20 条，报告 recall@3），总量 15h，从 B6 扣。**
3. B4c 可选：SSE 流式输出 ≤3h，从 B6 扣；做不完不做。
4. 把「周日 6 问」写进本文件，替代小时统计：① 本周能否闭卷写出至少一个核心函数；② 至少一个可运行功能；③ 独立定位并修复一个 Bug；④ 不看资料讲清一个原理；⑤ LeetCode 和专业课完成；⑥ 没有因新技术擅自改主线。
5. 跑判断清单第 1、3 条（Boss直聘 1 小时。12/20 改口径：不用平台的学历筛选，筛选会把结果变成必然）：① 搜"Agent 实习"，打开前 30 条 JD 正文，数正文明确写"本科及以上 / 本科在读"的条数（< 5 说明岗位假设在形式上就不成立）；同时记两个真实性信号：14 天内发布的有几条、HR 近 3 天活跃的有几条（长期挂着、HR 不活跃的按僵尸岗位看待）；② 筛"实习薪资 150–300/天"看岗位数（多数 < 120 说明薪资假设错）；③ 搜"存储 / 基础架构 实习"，数杭州 / 深圳有几条、正文写 2028 届本科的有几条（MiniMax 存储实习为北京 / 上海，12/19 已核实）。岗位是否"真招人"只能靠投递验证，对应预警线③。**12/20 首批 4 条（上海，5 格法）**：本科 4/4；到岗全部 ≥4 天/周 × 3–6 个月，学期中不可行，真正的门槛是到岗时间而不是学历；语言 Python 3/4、C++ 1/4；方向：创作类 Agent 2 条、Agent 运行时 / 平台后端 2 条（harness、执行闭环与 kvdb 的状态持久化同类）。继续数到 30 条，再切杭州、深圳各 10 条看学历 / 到岗 / 语言。
6. D1 简历规则加：学历如实写"统招专升本"；筛 JD：本科及以上、不写"四年制"、≤500 人优先。防"招转培"：凡实习要交培训费、押金、体检费的一律不投；投前用企查查 / 天眼查看公司经营范围，主营"教育培训"却招"开发实习"的不投。
7. 自动快照（12/19 建，云端定时任务「每周日就业行情快照」，每周日 07:10）：4 个固定查询（Agent 实习 / 大模型应用实习 / C++ 后端实习 / 实习日薪）的数字表，只看粗趋势；真正的数字仍是第 5 项手动数的 30 条。**三条预警线**：① Agent 实习前 30 条 JD 正文写明本科可投 < 5，连续 4 周（12/20 改：按 JD 正文数，不按平台筛选；同时记录 14 天内发布的条数，排除僵尸岗位）；② 150–300 元/天岗位数比 12/20 基线下降 > 50%，连续 4 周；③ 3–4 月投 50 家，简历通过率 < 5%。触发任一条才在周日复盘讨论改路线；平时不看招聘信息。**12/20 基线（首个自动快照）**：① Agent 实习 6 条 / 本科 6 / 硕士 0；② 大模型应用 6 / 5 / 0；③ C++ 后端 6 / 6 / 0；④ 日薪 150–300 相关 6 条，薪资 100–400 元/天。预警线②的基线以第 5 项手动数出的 150–300/天岗位数为准。
8. ☑ 12/20 定：A6b 两处 fail closed，2h，12/21 做，排在 kvcli 之前。
9. ☑ 12/20 定：B2b 加 Base64（+1h）；C5 改逐字节截断法；C2 加三项；D3 讲稿分四层。后三项不加总量。
10. ☑ 12/20 定：Linux 云主机编译运行 3h（B1a 之后），从 A 阶段剩余扣。
11. ☑ 12/20 用户要求可选项全做：A7（13h，12/21–12/23，排在 B 阶段之前）、B4c 的 SSE（3h，B6 归零）。砍单顺序：SSE → A7 的旧格式兼容 → 不动核心。
12. ☑ 12/20 定：周日 6 问扩为 8 问。
13. ☑ 12/20 晚外部输入（抖音「腾云程序员」loss 3.11→3.06 视频，用户对 AI 训练/调优岗感兴趣、问是否越老越值钱）：核实结论——视频是教学演示；「AI Infra 平均月薪 73702 / 岗位数 +1064.44%」出自脉脉 2026 春招报告（高薪岗 TOP20、非应届口径）；「500 万缺口」是「人工智能训练师」口径（含数据标注），不是训练算法岗；本科应届 13–17k、年薪 80–200 万无出处。大模型算法/训练岗普遍硕士起，当前不投；与长期「AI Infra / 系统」方向一致，不动主线。下周日加两个数：Boss直聘 搜「AI Infra 实习」「大模型训练 实习」，各记本科可投条数。
14. ☑ 12/20 晚第二份外部审查（大白话版：短期 AI 应用/后端 → 长期 AI Infra；高薪与稳定分开理解）评判：方向与现计划一致，不推翻任何安排。吸收：能力复利 vs 框架折旧；值钱的是解决新人解决不了的问题；视频 loss 3.11→3.06 不能说明模型变好。打折扣：其时间表「工作 1–2 年考研」与「工作 2–5 年深入系统」重叠（读研那 2–3 年要算进去，5 年后 = 研究生毕业后 1–3 年）；「AI Infra 当前门槛更高」不精确，本科可投的 Infra 实习存在，对冲线就是为此；考研方向（体系结构 / 系统 / 分布式）2029 年申请时再定，现在不研究；「参与真实生产系统」在拿到实习前用「把 kvdb 当生产系统做」替代（C2b 社区审查、C5 截断法）。
15. ☑ 12/20 定：新增《课堂自学清单.md》（不计入每天 8h，白天上课没电脑时用）。六板块轮换，每天 2 块（1 门 408 + 1 个技术块），周六小测、周日复盘；检验方式：平时「考我」出题、周六 10 题闭卷。
16. ☐ 12/21 晚外部输入：抖音面经《12.9 面试》16 题（Java 智能客服 / RAG 方向，原帖 https://v.douyin.com/LJbuicO6iWE/ ）。全部围绕 RAG 应用层：项目流程、意图分析、向量数据库、Redis、RAG/RAGFlow、LangChain4j vs LangChain、MCP vs Function Calling、幻觉怎么发现/解决、文本切分、RAG 效果、召回率/精准率、重排模型、Python、分布式/微服务、能否胜任。**不考 WAL/CRC**。对照现计划：B4/B4d 覆盖向量检索、切分、效果评测（recall@3）；B4b LangGraph 覆盖「会一个 Agent 框架」；D2 八股覆盖 MCP/Function Calling；《苍穹外卖》的 Redis 归 D2 复习。**未覆盖**：意图分析、RAGFlow、重排模型、分布式/微服务（计划明确暂不学）。周日决定：D 阶段前要不要加一份「AI 应用层面经概念」小抄（只背概念 + 用自己的项目举例，不改主线、不砍 A7/B 阶段）。另：12/20 手动数 JD 的 4 条里 2 条创作类 Agent、2 条 Agent 运行时/平台后端，两类都要有准备。
17. ☐ 12/22 晚外部输入：培训班批量产出 AI Agent 人才、短视频大量 Agent 教程 → 用户想「避开这些人、学真正无法替代的、改路线」。当场结论：路线不变——培训班批量产出的是同质化的应用层调用者（会调框架、会拼 demo），kvdb 的底层细节（WAL / CRC / 一次 fwrite / 长度前缀防粘连）正是差异点；12/15 脉脉报告 AI 技术底座供需比 0.71，比 AI 应用 1.32 更缺人。周日决定：简历 / README 的差异化表述怎么强调「底层」，不改主线、不砍 A7/B 阶段。
18. ☐ 12/25 晚 用户想法：AI 发展太快，是否改成「让 AI 直接做很多项目、自己只学『够用』的原理（能看懂代码）」？当场结论：不建议 —— 校招卡的不是「没成品」而是「被追问 30 分钟」；AI 让成品变便宜，能讲清 why / 能改 / 能 debug 才是信号；只学「够用」判不出 AI 给的代码对不对（本周已踩 GBK 0xd0、cwd、`wal_failed_` 位置、`fflush` 语义）。AI 的用法：代跑、验收、讲错因、查环境；核心函数仍自己敲。周日复盘再正式辩一次，学习时段不改路线。

**已完成**：
- 四件套：`count_char` / `starts_with` / `max_of` / `sum_of`
- 指针基础：地址、解引用、引用、指针算术、悬垂指针实验
- kvdb：`Put / Get / Erase` 走通，WAL 能写
- A1：`w3_recover_step1` 逐行读出 30 行 WAL
- A2：`w3_recover_step2` 重放 30 行 → 2 个 key（幂等验证）
- A3：修 `AppendWal` 静默失败（`wal_enabled_` / `wal_.valid()` 分开判断）和 `Erase` 顺序（先查再写日志），12 项检查全过
- 仓库文档：README、W3 复习卡、W3 函数速查
- A4-1：`Recover()` 接入构造函数，启动自动重放 WAL；空 value 崩溃已修；验收"删 WAL → 跑两次 → 0 / 2"通过
- A4-2：崩溃测试 `w4_crash_write`（100 条 Put 后 `TerminateProcess` 强杀）+ `w4_crash_verify`。修复前：100 个 OK、磁盘 0 字节、恢复 0；`AppendWal` 加 `fflush` 后：磁盘 1180 字节、恢复 100
- A4-3（12/17）：残缺尾行——`Recover` 对没有 `\n` 的尾行停止重放，并用 `feof` 确认到达文件末尾后，以 `_chsize_s` 把半截截掉。实验：半截 `P\tk7` 原本会造出假 key，并让下一条 `k8` 粘连丢失；修复后文件干净、`k8` 正常恢复

**下周（12/21–12/27，项目约 33h）**：12/21 A6b 2h + A7 起 3h → 12/22–12/23 A7 共 10h → 12/24 Linux 3h + B1a 起 2h → 12/25 B1a 完 2h + B2a 3h → 12/26 B1b 4h + B2b 起 1h → 12/27 B2b 完 3h + 复盘。12/27 验收：A7 通过（中间损坏返回 Corruption、残缺尾行仍截断、旧夹具回归），Linux 五个夹具通过，kvcli 四条命令 + Python 封装（Base64）能跑。（12/22 晚 A7 已提前完成 → 12/23 起可开 B1a：`kvcli.exe` 的 `put`/`get`。）

> 12/24 晚更新：B1a + B2a + B2b 已当天全部交付（commit `4ac981c` / `a509b83` / `b50c68a`），比周计划提前约 2 天 → 12/25 起直接进 **B1b（kvcli 补 del/scan，4h）**，之后 **B3（memory.log 换 kvdb，10h）**；12/27 周日复盘照旧。
>
> 12/25 晚更新：**B1b + B3 均已交付**（03f53ab + 工作树改动），B3 提前完成 → **12/26 起进 B4（三个 demo：记住偏好 / 重启还在 / 崩溃后恢复，20h）**；12/27 周日复盘照旧。

---

## 每日日志（一行）

- **12/15** A1–A3 通过。WAL 读出 30 行、重放得 2 key；修了 AppendWal 静默失败和 Erase 顺序，12 项检查全过。发现 `fwrite` 不等于落盘，A4 处理。
- **12/15 晚** A4-1 进行中：`Recover()` 接入构造函数，编译通过。发现 `Recover` 对空 value 会崩（`val == nullptr`），待修；`main.cpp` 待加恢复打印。`从零讲解.md` 第 4 章已重写为当前代码。
- **12/16** A4-1 收尾 + A4-2 通过。手敲崩溃测试：`_Exit` 在 Windows 上仍会刷缓冲区（实验推翻了预测），改用 `TerminateProcess` 后——100 个 OK、磁盘 0 字节、恢复 0；`AppendWal` 加 `fflush` 后——磁盘 1180 字节、恢复 100。三个发现：`fwrite` ≠ 落盘、`_Exit` 不是真强杀、`fflush` 才兑现 OK 的承诺。
- **12/17** 闭卷重写 `Recover`（独立函数版，第一遍照抄作废；第二遍 4 个 bug：`strtok` 首参传 `nullptr` 崩溃、打开失败时 `fclose(nullptr)`、缺 `return`、没计数）。A4-3 残缺尾行三步：识别（无 `\n` 即停）→ 粘连实验（`k8` 丢失、出现假 key `k7P`）→ 截断（`"rb+"` + `_chsize_s`，`feof` 区分"残缺尾行"和"超长行"）→ 修复后 `k8` 正常恢复。晚上 A4-4：发现 600 字节 value 会让重启后 0 条恢复（`fgets` 只读 511 字节，被当成坏行后 `break`）；改为把分段读入的内容拼进 `std::string` 再解析，三岔路口（完整 / 残缺尾行 / 记录太长），修复后 3 条全部恢复，残缺尾行与崩溃测试回归通过。
- **12/18** 闭卷重写 `Recover`（`w4_newrecover_rewrite.cpp`）：第一版 7 处错——4 处编译（`valid` 少括号、`erase[key]`、缺 `<cstring>`/`<io.h>`）、3 处逻辑（`\r` 判断方向反、`op||key`、空 value 未处理，后两处是 12/16 修过又回来的）。修复过程中把第 22 行的 `line.empty()` 误改成 `!line.empty()`，导致五个文件全部 0 条、`torn_cut.wal` 被截成 0 字节——`good` 没累加就把文件砍光。改回后五个文件（crash / torn / long / badmid / torn_cut）全部与预测一致。两个破坏性实验：去掉 `continue` → `long1` 静默截成 502 字符、map size 不变；去掉 `pop_back` → value 带换行、不报错。A5 `Scan()` 加入 `KVStore`，`w5_scan_test` 通过。课堂完成《W4-Recover纸上跟踪》。
- **12/19** A6 三个数字：手敲 `w6_bench`（`steady_clock` 计时、`_filelength(_fileno())` 取文件大小）。第一次运行全部无效——CLion 工作目录在 build 目录，`data/` 不存在，`Put` 返回的 `Status` 被扔掉导致静默失败；改为统计 `failed` 并把工作目录改回 `D:\kvdb` 后正常。结果：Put ≈ 19–22 万次/秒，Get ≈ 1,000–1,150 万次/秒，恢复 10 万条 ≈ 33 ms，WAL 大小 11780 / 137780 / 1577780 与公式 N×4 + 2×Σlen(key) 逐字节一致。预测对账：Get 比 Put 快 35–100 倍（预测 10 倍，低估）；恢复耗时不是每步涨 100 倍；首轮 Recover 1000 条要 13 ms，第二轮只要 0.5 ms，且同一轮内第二次打开与第一次相当——13 ms 是一次性开销，不是 Recover 的固定开销，上一轮"固定开销 13 ms"的结论作废。修复 `wal_bytes()` 重启后为 0：`Recover()` 末尾加 `wal_bytes_ = good`。LeetCode 73 矩阵置零（O(1) 空间标记法）。新增《W5-复习卡》（易错表、三岔路口、Scan、三个数字、测量方法、自测 14 题）。`fflush` 代价实验（临时副本，不动源文件）：预测 100 倍，实测约 6 倍（Put 17–22 万 → 109–128 万次/秒）。首次打开刚写完的文件偶发多出约 10 ms 再次出现，结论从"一次性"改为"时有时无、原因未确认"。
- **12/20（周日复盘）** 模拟面试 4 题：第 2 题「Put 返回 OK 承诺什么」答成"只到 stdio 缓冲区"，这是 12/16 修过的 bug 的残留误解，已纠正（OK = fflush 成功，数据在页缓存；不承诺断电）。评估 12/19 外部审查（ChatGPT）：7 条技术点对照源码核实属实；最有价值的是指出 C5「6 次 fwrite 后逐个强杀」不成立（数据在 stdio 缓冲区），改为逐字节截断法。三项决定：B4d 定为检索 13h + 小评测集 2h；A6b 两处 fail closed 2h；Linux 编译 3h。README 补"单线程"与"Windows/MSVC 实测"。B6 缓冲 19h → 3h，A7 降级为不做。晚：用户要求可选项全做，改为 A7 提前到 B 阶段之前（12/21–12/23，13h = A 阶段剩余 7h + C5 借 6h），SSE 纳入 B4c（B6 归零），周日问句扩为 8 问。晚：抖音 AI 训练岗视频（ChatGPT 式市场总结半真半假）；核实后记入议程第 13 项，主线不变。
- **12/21** A6b 完成（fail closed 两处 + `long long`）。手敲：`wal_failed_` 先放错到成功路径（第 75 行）→ 改到短写/fflush 两个 `return` 前；`status_` 两处置位（构造 + Recover），Put/Get/Erase 开头检查。中途两个理解卡点：`return` 是结束函数不是输出（第 59 行 `!wal_enabled_` 直接返回 OK，纯内存模式只写内存不写文件）；`wal_failed_` 是给下一次调用看的（返回的 Status 只属于本次调用）。验证：`w7_a6b_test` 坏路径三函数全 code=2、`v=untouched`；临时文件 `icacls /deny RD` 模拟 reader 失败 → `recover open failed`。**A7 开始**：定稿新 WAL 格式（`KVW1` + `[length][crc32][payload]`，payload = `op|klen|key|vlen|value`，CRC 只算 payload，length 上限 64MB；旧夹具重新生成、不写旧格式兼容）；`crc32.cpp` 查表法通过标准校验值。剩：`AppendWal`/`Recover` 改写、夹具重新生成。
- **12/22** 白天：课堂背诵卡（TCP 三次握手/四次挥手、HTTP、Python subprocess）。晚 21:50 起 A7 主体：`AppendWal` 整条记录一个 buffer 一次 `fwrite`；`Recover` 四岔路口（正常 / 残缺尾 / length 不合理 / CRC 不符）。三个坑：① `AppendWal` 末尾漏 `wal_bytes_ += written; return Status::OK();` → 未定义行为 → `w6_bench` 抛 `std::length_error`（0xe06d7363）；② `w7_wal_test` 第一次跑 cwd 是 `cmake-build-release`（没有 `data/`）→ 全 FAIL + 空 vector `memcpy` 崩 0xC0000005，working directory 改回 `D:\kvdb` 后 19 PASS；③ `w4_crash_write.exe` 是 12/16 的旧 exe（文本格式）→ 生成的 crash.wal 还是文本、scan size = 0，重新 link 后 100。数字：`w6_bench` 24784 / 267784 / 2877784（4 + Σ(17+klen+vlen) 全对）、crash.wal 2484；夹具 torn 67→56→46、torn_cut 46、long 626、badmid 67；`w7_fixtures` 8 PASS、`w4_torn_append` 3。晚插曲：用户被「培训班批量产 Agent」撬动想改路线 → 记周日议程第 17 项，主线不动。
- **12/23** 休息（A7 于 12/22 提前完成，今天的空档用来歇）。B1a 顺延到 12/24。
- **12/24** B1a-L 完成（云主机 `/home/user/kvdb`）：g++ 编译暴露 4 处 Windows 专用 API（`<io.h>`/`_filelengthi64`/`_chsize_s`/`<windows.h>`）→ 加 `#ifdef _WIN32`/`#else` 分支 + `FileSize()`/`TruncateFile()` helper；`w4_newrecover_rewrite` 用 `if(WIN32)` 屏蔽。Linux 跑通五个夹具（w7_wal_test 19 PASS、w7_fixtures 8 PASS、crash 100 / verify 100 / scan 100 / torn_append 3）。改动回填 Windows → MSVC 重编验证 → commit 684a551 已 push。
- **12/24 晚** B1a + B2a + B2b 连做：`kvcli.cpp`（put/get，退出码 0/1，stdout/stderr 分流，commit `4ac981c`）→ `py/b2a_try.py`（踩 cwd 坑 `wal open failed`；踩 `get city` GBK `0xd0` UnicodeDecodeError → kvcli 加 `AnsiToUtf8` + `argbuf`，commit `a509b83`）→ `py/kvclient.py`（Base64、`KvError`、`get` miss→`None`、`stdout[:-1]`，`py/b2b_try.py` 5 行全对，commit `b50c68a`）。另：排查系统卡顿（12 天没重启 + 快速启动 + 292 进程）→ 重启 + 禁了 13 个启动项；C 盘清了 VS 更新残留 2.3 GB。
- **12/25** 白天课堂自学：操作系统（inode / 目录项 / fd / 文件对象 / FILE* + stdio 缓冲 → 页缓存 → DMA，配交互图），3 道口述题未答；Python 块（编码 / json / argparse / pathlib）未看。晚：**B1b** `kvcli` 补 `del`/`scan`（手敲 71→96 行，commit `03f53ab` 本地）；**B3 完成**：`py/kvclient.py` 补 `delete`/`scan`，新建 `D:\ai-agent\memory_store.py`（`mem:NNNNNN` 一条消息一个 key，JSON value）、`b3a_try.py`（两遍 3→6）；`b3b_setup.py` 清 6 条测试键 + 迁 `memory.log` 3 条（→ `.bak`），`agent.py` 接入 `append_message`/`load_messages`、删 `read_data()`，跑通输出 206。踩坑：`key=[]`/`ks-_keys()` 笔误、`import kvclient` 在 `memory_store` 前（sys.path 未插）、末尾 `print(run_agent(...))` 漏敲静默 exit 0、名字 `'-'` 敲成 `'_'`。另：讨论「AI 直接做项目、只学够用原理」→ 写进周日议程第 18 项。