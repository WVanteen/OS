# TASK-04C：RISC-V64 进程边界测试

> 2026-12-15 后续验证：TASK-04D 当前工作树的非法参数和子进程保护专项已通过，具体范围与剩余限制见 [TASK-04D-2B](PROCESS_ARGUMENTS.md)；下文保留 2026-12-14 的修复前记录。

日期：2026-12-14。人员及人工审核待确认；测试基线 HEAD `7e1e0afe8b762af74b9ef85ca6282ef515dc91f3`，开始时 `main` 工作区干净。历史阶段提交 `0231f71`、`38ac3ed`、`7e1e0af` 已存在。官方参考源码 commit `8b58dd16d26d30f7c74d48d5832d870d3051b703`。本轮仅新增专项测试和记录，没有修改内核、Cargo.lock、vendor 或工具链。

## 环境与方法

使用 nightly-2024-02-03 / rustc 1.77.0-nightly、RISC-V bare-metal GCC 10.2.0、QEMU 10.0.2；ArceOS Make 构建，`ARCH=riscv64 PLATFORM=riscv64-qemu-virt MODE=release SMP=1 LOG=off FEATURES=fp_simd BLK=y NET=y BUS=mmio`，Cargo `--locked --offline --target riscv64gc-unknown-none-elf --release`。每个程序使用单独 AX_TESTCASES_LIST 内核、FAT32 镜像写时复制及 15 秒 QEMU 超时。用户 ELF 均经 readelf 检查为 ELF64 RISC-V EXEC、入口 `0x1000`、包含 LOAD 段。原始命令、编译日志、ELF 检查、QEMU 原始串口和状态保存在本机被 Git 忽略的 `build/task-04c/`，不会随仓库克隆。

内核源码与官方用户库文件清单的构建前后摘要均为 `bf91eb80c6aa7fa049f56601d0af2be5ee44dadec4526375e28776ebb6ebd81b`；Cargo.lock 为 `711048359051f7089a33bfba29d0616f2e5078ccb5c082aa0a7ec6686a513169`。本机配置、工具链等未制作不可变快照。测试不等于正式 EXT4 评测，LOG=off 下 QEMU 状态 0 也不代表用户程序成功。

用户库 syscall 返回裸负 errno，不使用 libc `errno`；专项测试用 RV64 ecall 调用 wait4（260）和 clone（220），与 [用户库封装](../../references/testsuits-for-oskernel/basic/user/lib/syscall.c) 一致。参考仓库被 Git 忽略，该链接在普通克隆中不可用。

## 实测结果

| 项目 | 分类 | 实际结果和证据 |
| --- | --- | --- |
| 父子 PID | 已确认缺陷 | `ppid/qemu.raw`：父 PID 4、子 PID 5，但子 getppid=1；wait 返回 5、状态 1792（子退出码 7）；测试 `FAIL`。 |
| 指定 PID 的 WNOHANG | 已确认缺陷；该测试未完成收尾 | `nohang2/qemu.raw`：目标及看门狗均就绪，调用未返回，QEMU 超时 124；看门狗释放亦未输出。另一次计时复现从 READY 输出至宿主超时 14.275 秒，**不是**精确的 syscall 耗时。 |
| wait4 非法 options | 已确认缺陷，后续检查未完成 | `winval/qemu.raw`：options `0x10` 导致 `task.rs:37` unwrap panic；未返回 EINVAL，不能执行后续 getpid/write。QEMU 状态 0。 |
| clone 非法组合 | 已确认缺陷 | `clinv/qemu.raw`：`CLONE_THREAD | SIGCHLD`、缺少所需共享标志却返回子 PID 5，子退出码 77 并被回收；后续普通 fork/wait 成功，测试 FAIL。 |
| clone 内核未识别位 | 已确认缺陷，后续检查未完成 | `clunk/qemu.raw`：`0x02000000 | SIGCHLD` 在当前 CloneFlags 中未定义，导致 `src/task.rs:70` unwrap panic。该位是 Linux 的 CLONE_NEWCGROUP，不能称为 Linux 未知位；无法继续检查后续普通 clone。 |
| 重复等待与回收 | 已通过本次有限范围 | `wrepeat/qemu.raw`：连续 16 次 fork、exit(3)、等待得到 PID 和状态 768，再次等待得到 `-ECHILD`（-10），输出 PASS，无 panic，QEMU 状态 0。 |

WNOHANG 同步使用管道：目标子进程先发送 READY 后等待释放；第二个看门狗也先通过管道确认启动，再 sleep 1 秒发送释放。对照 `nctrl` 将 wait PID 改为 -1，原始日志中 1 ms 返回 0，随后看门狗运行且程序 PASS；指定 PID 版本保持完全相同的同步设计但超时。另存首版 `nohang` 日志；其测试源码在 `build/task-04c/wait4_nohang-first.c`，后续强化了看门狗就绪握手。超时前缺少返回值，因此目标子进程最终回收、调用后续路径和准确 syscall 时长均未完成验证；看门狗为何未释放尚未单独定位。

## 源码依据与最小后续方案

- 父子关系：`TaskExt::new` 在 [task.rs](../../src/starry-next/src/task.rs) 初始化 parent_id 为 1；`clone_task` 将子进程登记到父 children，却未在创建时设置子 parent_id；getppid 返回该字段。建议 TASK-04D 在创建子任务时按支持的 clone 语义设置父 ID，配合多代父子测试；不要简单宣称已支持所有 clone flags。
- WNOHANG：`sys_wait4` 在处理 WNOHANG 前调用 `wait_pid`；指定 PID 分支使用 `child.join()`，其 `wait_until` 等待任务退出。已定位该顺序与非阻塞语义冲突；超时期间看门狗不输出的具体调度原因仍待验证。建议分离查询状态与阻塞等待，避免持有 children 锁跨越阻塞，并复测指定/任意 PID、运行中/退出态和子进程回收。
- 参数处理：`WaitFlags::from_bits(...).unwrap()` 与 `CloneFlags::from_bits(...).unwrap()` 可触发上述 panic；已识别 clone flags 未按组合实现语义。建议对无效参数返回 EINVAL，对未支持的已识别功能作明确错误处理，并先于资源分配验证；在实现前核对目标 ABI 和错误优先级。
- 退出与回收：`sys_exit` 调用 axtask exit，退出码由 `notify_exit` 保存，`wait_pid` 将退出码左移 8 位并在成功后移除 child；退出任务 GC 以引用计数决定何时释放。本次 16 次循环证明有限次回收及 ECHILD，不证明无资源泄漏，也未覆盖并发、多父等待、进程组或异常退出。

本轮未运行 TASK-04A 的 21 项或六项官方回归；82/82 仍为此前记录，不能称为本轮重跑。后续修改后应回归五项专项、clone/fork/exit/wait/waitpid/yield、前 21 项 basic、brk 边界/fork/exec、ENOSYS、目录 FD 及 FD/pipe 专项。LoongArch64 和正式评测均未验证。

## 证据摘要

每个子目录的 `sha256.txt` 含内核 ELF/BIN、用户 ELF、初始镜像、串口和退出状态；`run.log` 与 `extra-nohang-2.log` 保存构建命令。以下为关键原始串口哈希，文件内容仍需本机完整证据验证：

| 运行 | QEMU 状态 | 原始串口 SHA-256 |
| --- | ---: | --- |
| ppid | 0 | `07d0c1d80a26b91c992da65d31e89b02bdfc398ab3fd79ad38f0731061953ad8` |
| nohang | 124 | `73fe3cf1781a0d0d7e9528147e852b0efcde67c626067735afc7c8b2a956d75c` |
| winval | 0 | `615d6c36ddf8cb5dbda1449b13cee40439e3b6cd2f793d7dc54c7b693941b361` |
| clinv | 0 | `89ee2764489c474063254ac40d0a356696d04ec016fbb906174091c59c241035` |
| clunk | 0 | `a9afad956f895ddbecb6a07446acc86d1ff0cb7d25fe740bf401125ff8652249` |
| wrepeat | 0 | `2ab97e91d8c32df80d8bc5e64f5f1b06323173551d99dc364cbaf9a5dfdc7ede` |
| nctrl | 0 | `b0bfb96a577cc596671fb278552ce9aa20d9d029a4a46d8a40c8918fb4cb3383` |
| nohang2 | 124 | `834696f7a85e8a2545e08c6ad97d2dcb31bb0ed46378943090a6a5b62987ccad` |
| nohang-timed | 124 | `834696f7a85e8a2545e08c6ad97d2dcb31bb0ed46378943090a6a5b62987ccad` |

测试源码 SHA-256：

- `clone_invalid.c`：`7f4a93a2072cac451d4f80ef702ef65a08eb2713421a70841ea3eb8d364877e1`
- `common.h`：`cf774008929f1144e459ccaa95914db4894a53e00388cfe1b6f3c60d09861ec9`
- `parent_pid.c`：`119b4c389b527b3c7ffa2dd68cfc99c1303880d3b3b7241b98ce884c83b339ba`
- `wait4_invalid.c`：`db188a73b3aa08b19896f5dbe76ec6896772a962ac470dd525a457cbca47e846`
- `wait4_nohang.c`：`daa0517e987b6fcb8b6cf1ad2659f5b4074f59512ffb7313ef91fc82464979e8`
- `wait4_repeat.c`：`d1676ea480855f1375c56672d0691efd451ae0d3764e8dfa9805535e5aaf38a8`

初版 nohang 测试源码摘要 `b718ffb030a49daf523d0c12422b58ff578eb9420420db4c940307bbac151547`；强化版源码及对照代码见 [测试目录](../../tests/process-boundary/)。完整镜像、日志、ELF 和编译缓存均保留在本机 build，不建议提交。

AI 辅助：Codex 根据源码设计测试、构建并运行 QEMU、整理结果；人工审核待完成。
