# TASK-04D-2A：clone/fork 等待调度回归修复

日期：2026-12-15；Git HEAD `7e1e0afe8b762af74b9ef85ca6282ef515dc91f3`，含 TASK-04C 与 TASK-04D 既有未提交工作。开发人员及人工审核待确认。

TASK-04D 等待路径删除了原本直接使用的 axtask 调度让出；`axstd::thread::yield_now` 所在 arceos_api 当前未开启 multitask，因此无法让 Ready 子任务运行。TASK-04D-1 的隔离 A/B/C 对照与原始证据位于本机 `build/task-04d-isolation/`；C 在保留其余 B 修改时仅替换该调用导入，clone 与 fork 堆隔离恢复通过。

本轮仅在 `src/starry-next/src/syscall_imp/task/task.rs` 将 `use axstd::thread::yield_now` 改为 `use axtask::yield_now`，针对实际阻塞 wait4 路径恢复调度；相对 TASK-04D 工作树 +1/-1。未修改其他内核逻辑、TaskExt 析构或分配器。此前 brk 联合运行的连续 8 MiB 分配失败尚未修复。

## 测试环境与结果

RISC-V64，nightly-2024-02-03，Cargo `--locked --offline`；`ARCH=riscv64 PLATFORM=riscv64-qemu-virt MODE=release SMP=1 FEATURES=fp_simd BLK=y NET=y BUS=mmio`，QEMU 10.0.2、128 MiB、35 秒超时。复制 TASK-04D 已有 FAT32 镜像并启用 `snapshot=on`；用户 ELF 复用 TASK-04D 产物。命令、构建日志、独立 ELF/BIN、原始串口、QEMU 状态和校验均在本机 `build/task-04d-2a/`。

每项运行两次：`LOG=off` 原始串口用于判分或检查专项 PASS；单独构建并运行 `LOG=info` 以记录内核报告的用户任务退出码。**退出码属于独立的 info 运行，不能冒充 off 运行的任务退出日志。**两种模式均检查完整输出、QEMU 状态和 panic。专项测试不是官方评分程序，官方判分不适用。

| 程序 | LOG=off 测试结果 | QEMU 状态 off/info | LOG=info 用户任务退出码 |
| --- | --- | --- | --- |
| clone | 官方评分 4/4 | 0 / 0 | Some(0) |
| fork | 官方评分 3/3 | 0 / 0 | Some(0) |
| ppid | PASS：父 PID 4，子 PID 5、ppid 4，父回收成功 | 0 / 0 | Some(0) |
| nohang | PASS：就绪握手后指定 PID 返回 0，记录 0 ms；随后释放和回收 | 0 / 0 | Some(0) |
| wrepeat | PASS：16 次等待及重复等待 `-ECHILD` | 0 / 0 | Some(0) |

两项官方评分均由固定测试仓库 `8b58dd16d26d30f7c74d48d5832d870d3051b703` 的 `test_runner.py` 直接读取未处理串口；评分 JSON 在各自 `off/judge.json`。任务退出日志来自 `info/qemu.raw`。无意外 panic 或超时。

## 摘要及边界

构建时源码清单 SHA-256 `114ba390740eb7f172291edea75e65ffbd54f72308fda9b1a373fe09d8d97d46`，运行后重新计算一致；清单是 Starry-next 与官方 basic 用户源的保守超集，非不可变快照。Cargo.lock SHA-256 `711048359051f7089a33bfba29d0616f2e5078ccb5c082aa0a7ec6686a513169`；初始镜像 SHA-256 `bb90fb4694fc527564cef0fd029a893c2d2ac2270a1a28859ebdf3b01377db34`，运行后未变。每次内核 ELF/BIN、原始串口及状态摘要见对应 `sha256.txt`。

| 程序 | off 原始串口 SHA-256 | info 原始串口 SHA-256 |
| --- | --- | --- |
| clone | `d3a20d4f2d71cbf564c310f1a5cf22915a6947a510ad0b0b34ff428921879b96` | `da9910d73dec9f94e05b29119c47d93038db109b6656fe6b2bcf69d2f104ba26` |
| fork | `d2b12051a59d5767c8ae44364acdcdc44baac526cb7c503f9f8b0667a6601b0a` | `e03e01b78ec72d27ad7e7b07c265a9c2b3c9bccd53860a1092beae80750c01d9` |
| ppid | `cc5be826959f5b89fd6b2d4d0a3f8270b351f714e0f6d418b98baf5b6e8e0eb4` | `6b72614dfcf76850625f5b48220efeb8dae33ddff15d345ec3ee75b7ccbd5ca7` |
| nohang | `083d48ea8500044cfdb45ccb74c84b878066d69519ef38534094c1d0bd2b6f72` | `221bd2a7d1ead183ce9206164b367144a0af6b71f5c757179a91108a39c3f228` |
| wrepeat | `2ab97e91d8c32df80d8bc5e64f5f1b06323173551d99dc364cbaf9a5dfdc7ede` | `eed29c696c1c36308343d2194be1e8aa73d3647af319f533b5b9434b1a846186` |

本轮未执行完整 27 项回归，也未重新运行 brk、ENOSYS、FD 和管道等其他专项；TASK-04D 尚不能宣称全部完成。本地 FAT32 结果不代表正式 EXT4 赛事成绩。

AI 辅助：Codex 对照源码、执行单行修复、运行指定测试并整理证据；人工审核待完成。
