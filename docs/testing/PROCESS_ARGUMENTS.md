# TASK-04D-2B：进程管理非法参数边界验证

日期：2026-12-15；Git HEAD `7e1e0afe8b762af74b9ef85ca6282ef515dc91f3`，保留 TASK-04C、TASK-04D 和 TASK-04D-2A 未提交工作；开发人员及人工审核待确认。本轮未修改内核功能源码、Cargo.lock、vendor、分配器或 TaskExt 析构。

## 参数和子进程验证

| 场景 | 裸系统调用实际返回 | 结果 |
| --- | --- | --- |
| wait4 未定义 options `0x10` | `-EINVAL`（-22） | 原 `wait4_invalid.c` PASS，失败后 getpid/write 可用，无 panic |
| wait4 有存活子进程、options `0x10` | `-EINVAL`（-22） | 状态缓冲保持 -1234，随后 WNOHANG 返回 0；管道释放后正常等待到子 PID，退出码 37，再次等待返回 -ECHILD |
| wait4 已识别但暂不支持 `WUNTRACED` | `-EOPNOTSUPP`（-95） | 子进程依然可等待；这是当前项目策略，不宣称 Linux 对该合法选项也返回此值 |
| clone THREAD 缺少 SIGHAND、SIGHAND 缺少 VM、FS+NEWNS | 各 `-EINVAL`（-22） | 每次拒绝后 wait4(-1,WNOHANG) 为 -ECHILD，未观察到可等待子进程 |
| clone VM、FILES、NEWCGROUP | 各 `-EOPNOTSUPP`（-95） | 每次拒绝后均为 -ECHILD；NEWCGROUP 是 Linux 已定义但本内核不支持的标志 |
| clone 第 40 位超出当前 32 位 flags | `-EINVAL`（-22） | 拒绝后无可等待子进程，后续普通 fork/wait 成功 |

新增 [wait4_reject_child.c](../../tests/process-boundary/wait4_reject_child.c) 用管道确认目标子进程尚在运行并等待父进程释放，验证非法请求不破坏该子进程或状态缓冲；不使用固定延时。新增 [clone_reject_child.c](../../tests/process-boundary/clone_reject_child.c) 对每次拒绝均使用 wait4(-1,WNOHANG) 检查无可等待子进程，并验证正常 fork/wait。该检查不能证明不存在未登记到子列表的隐藏任务；源码路径在分配子任务前返回错误。已退出但尚未回收子进程的非法 options 路径本轮未单独构造。

## 回归及证据

沿用 RISC-V64、nightly-2024-02-03、Cargo `--locked --offline`，ARCH=riscv64、PLATFORM=riscv64-qemu-virt、release、SMP=1、QEMU 10.0.2/128 MiB、35 秒超时和 FAT32 snapshot。原有 winval/clinv/clunk 测试从当前源码重新编译，官方 clone/fork ELF 复用 TASK-04A 产物；新建镜像 `fsck.fat -n` 通过。

每程序各运行两次：off 原始串口用于官方固定版本评分器或专项 PASS；单独 info 构建与运行用于读取用户任务退出码。info 退出码不是 off 那一次运行的退出日志。两模式 QEMU 均为 0、未发现 panic/超时，info 用户任务退出均 Some(0)。专项不是官方测例，不适用官方判分。

| 程序 | LOG=off 结果 | QEMU off/info | INFO 用户任务退出 |
| --- | --- | --- | --- |
| winval | PASS，非法 options -22 | 0/0 | Some(0) |
| clinv | PASS，非法 clone 组合 -22，随后正常 fork | 0/0 | Some(0) |
| clunk | PASS，NEWCGROUP -95，随后正常 fork | 0/0 | Some(0) |
| wguard | PASS，非法 options 不影响存活子进程 | 0/0 | Some(0) |
| cguard | PASS，七种拒绝路径及无子进程检查 | 0/0 | Some(0) |
| clone | 官方评分 4/4 | 0/0 | Some(0) |
| fork | 官方评分 3/3 | 0/0 | Some(0) |
| ppid | PASS | 0/0 | Some(0) |
| nohang | PASS，返回 0，记录 0 ms | 0/0 | Some(0) |
| wrepeat | PASS，16 次正常等待与重复等待 -ECHILD | 0/0 | Some(0) |

官方评分器直接读取未处理 off 串口，测试仓库 `pre-2025` / `8b58dd16d26d30f7c74d48d5832d870d3051b703`。本轮不是完整 27 项联合回归，不代表正式 EXT4 赛事评测；此前 brk 联合运行的连续分配问题未修复。

源码及官方测试用户源码清单 SHA-256 `114ba390740eb7f172291edea75e65ffbd54f72308fda9b1a373fe09d8d97d46`，运行前后相同（非不可变快照）；Cargo.lock `711048359051f7089a33bfba29d0616f2e5078ccb5c082aa0a7ec6686a513169`；初始镜像 `b24e5b5ef8aa7ed0ff7f3867bb0a5840bd16015e68e78f504c420c3affb1cc91`。新测试源、各个用户 ELF、镜像、内核 ELF/BIN、原始串口和状态摘要分别见本机 `build/task-04d-2b/source-inputs.sha256`、`user.sha256` 与各模式的 `sha256.txt`；这些内容被忽略，不随 Git 克隆提供。

| 程序 | off 原始串口 SHA-256 | info 原始串口 SHA-256 |
| --- | --- | --- |
| winval | `33497cc4ac3a884b7242f11a15ba681ed3248976293903507175f5f7df58e97d` | `6900166d372f2b45b823e897dffd42f8f8746d30afca150db9c2eddb66e4e1ca` |
| clinv | `aab5a2bd823f4f2122e8504e30dfbc20f56d60822719af8f11bf08598a5733d4` | `c4c64a8ad25e9d96ae11c25458aef5ab1d6bd500a08b2962a8b75152f1293513` |
| clunk | `1d3e0b7160bb4480cc71e26db0503e270fa74b75419f2b8669b4e45cf169f912` | `64f35b07c4f4f47aba4cf119a8e7b6292a4dfa9c82e506244a27ab1d20a15959` |
| wguard | `05ccfbfd78c6f67cc2524e4c5bc64b1ac8eeaea4b5211f67e6e07a3383e2fe08` | `a2332f81c83ca0437ae39f171add9b38cee83db3f39a1e3e949b1b582de4df18` |
| cguard | `4f2135676f6c98036398d6c2aca0964f265a28c7ea5d1607681ad9f943379ba0` | `63d5f56a5f7f807d4fb6b05ff12257ad8c869f55d4e1e962a92971e50add624a` |
| clone | `d3a20d4f2d71cbf564c310f1a5cf22915a6947a510ad0b0b34ff428921879b96` | `41414ce04bb4ab36a5a9b3e1720f2405b6a9115123c42f7df3146c731df61b06` |
| fork | `d2b12051a59d5767c8ae44364acdcdc44baac526cb7c503f9f8b0667a6601b0a` | `601f77f68da21d731ad002fbc7b25b761b593288d7c5dd5b2b1f92906c06ab4d` |
| ppid | `cc5be826959f5b89fd6b2d4d0a3f8270b351f714e0f6d418b98baf5b6e8e0eb4` | `664f889907ba59b97997c1aadd13643fb8c619b017e9f27a97c62950a3f4e993` |
| nohang | `083d48ea8500044cfdb45ccb74c84b878066d69519ef38534094c1d0bd2b6f72` | `5e36d32518955d07b3a65e7c888d0e847cea2447f4a05fb4ffecafd4a891c176` |
| wrepeat | `2ab97e91d8c32df80d8bc5e64f5f1b06323173551d99dc364cbaf9a5dfdc7ede` | `5d9eec85c763e81ddd5668b0da80527586569e2f9d36d353661361c9e9f48328` |

命令和原始记录入口：`build/task-04d-2b/run.sh`、`run.log`、各 case 的 `build.log`、`qemu.raw`、`qemu.status`、`qemu-command.stderr`、`verification.json`；clone/fork 另含 `off/judge.json`。

AI 辅助：Codex 审查并新增测试、构建运行和整理证据；人工审核待确认。
