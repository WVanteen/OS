# 第一批 basic 测例：基线与回归

日期：2026-12-03。团队 HEAD `2ccc28a`，开始时保留未提交的 ENOSYS 分发修复、exec 缺失文件修复和既有文档、专项测试。官方参考 `testsuits-for-oskernel` 的 `pre-2025` commit 为 `8b58dd16d26d30f7c74d48d5832d870d3051b703`。

## 测例与实现

| 测例 | RISC-V64 实际调用及编号 | 已有实现及依据 | 测例和判分重点 |
| --- | --- | --- | --- |
| getppid | `getppid` 173 | `src/syscall_imp/task/thread.rs` 的 `sys_getppid` 返回任务的 `parent_id` | 测试要求正数，评分检查成功消息；`getppid.c`、`getppid_test.py` |
| uname | `uname` 160 | `src/syscall_imp/system_info.rs` 的 `sys_uname` 填充 UtsName | 返回非负并打印字段，评分检查 `Uname: `；`uname.c`、`uname_test.py` |
| getcwd | `getcwd` 17 | `src/syscall_imp/fs/fs.rs` 调用 `arceos_posix_api` 的 `sys_getcwd` | 用户缓冲区非空，评分匹配路径及成功消息；`getcwd.c`、`getcwd_test.py` |
| times | `times` 153 | `src/syscall_imp/time.rs` 的 `sys_times` 从任务读取统计 | 返回非负，评分检查消息和四个非负字段；`times.c`、`times_test.py` |
| sleep | `nanosleep` 101、通过 `get_time` 间接 `gettimeofday` 169 | `src/syscall_imp/task/schedule.rs` 转发至 POSIX `sys_nanosleep`，时间读取见 `src/syscall_imp/time.rs` | sleep 返回 0，前后时间有差，评分检查成功消息；`sleep.c`、`sleep_test.py` |

测试源码和评分文件均位于 `references/testsuits-for-oskernel/basic/user/src/oscomp/`；公共用户库启动、测试标记和输出还依赖 exit 和 write。上述是既有实现验证，并非本轮新增系统调用。

## 基线结果

在本轮任何内核修改前完成基线测试，五项均直接通过；本轮没有必要的失败修复或对应错误路径新增测试。

| 测例 | 基线判分 | 日志可确认的输出和返回条件 |
| --- | --- | --- |
| getppid | 2/2 | 输出 ppid 1 |
| uname | 2/2 | 打印 Uname 字段；断言返回非负，未打印精确返回值 |
| getcwd | 2/2 | 输出路径 `/`、成功；用户库返回非空，未打印精确返回值 |
| times | 6/6 | 返回值断言非负但未打印；四个 tms 字段均非负 |
| sleep | 2/2 | `sleep(1)` 返回 0（源码 assert），输出 success；未直接打印时间差 |

各任务均以 0 退出；日志未见内核 panic，QEMU 在规定超时前正常关机、状态为 0。测例输出不证明全部错误路径及 Linux ABI 语义正确。

## 回归结果

同一次构建和运行同时作为九项回归：write 2/2、getpid 3/3、gettimeofday 3/3、brk 3/3、getppid 2/2、uname 2/2、getcwd 2/2、times 6/6、sleep 2/2，合计 **25/25**。brk 边界和 fork 堆隔离、exec 成功重置及不存在文件失败保留旧堆，以及 ENOSYS 三组专项均输出 PASS 并以 0 退出。此次没有源码修复，因此基线与回归使用同一次运行；并非声称重新测试了修复前的旧版内核。

已通过的五项由现有 Starry-next 实现直接通过；brk 是团队已有增量，其他已有未提交 ENOSYS 和 exec 修复也在此次内核中。不能将五项记作本轮新实现。

## 命令、证据与边界

- 用户程序编译命令及逐命令日志：`build/basic-first/build-user.sh`、`user-build.log`；五个官方源码使用 RISC-V 裸机 GCC 和现有 `build/starry-basic-write/libulib.a`。
- 内核构建命令及日志：`build/basic-first/build-kernel.sh`、`kernel-build.log`；隔离目标目录，`--locked --offline`。
- 镜像从 `build/brk-exec/user/disk-post.img` 复制，再在 `build/basic-first/user/` 执行 `../../starry-brk-impl/fat-tool/target/debug/probe-fat-tool disk.img getppid uname getcwd times sleep` 和 `fsck.fat -n disk.img`；`image.log` 记录写入验证。
- QEMU 命令：`build/basic-first/run-qemu.sh`、`run/command.log`；原始 `run/qemu.log`、去 ANSI 的 `run/serial-plain.log`、`run/qemu.status` 和固定参考版本 `test_runner.py` 的 `run/judge.log` 保留于被 Git 忽略的 build 目录。以上文件不会随仓库克隆。
- 使用 FAT32 和已有用户库、专项二进制及镜像副本；不等于完整官方 EXT4、BusyBox、镜像和评测机流程。

本轮内核源码新增 0 行、删除 0 行；现有相对 HEAD 的内核 diff（分发 7 增 2 删、exec 2 增）来自此前工作，不计作本轮贡献。

## 已知限制和 AI 辅助记录

现有 getppid 父子关系维护、uname 的固定字段、getcwd 的 syscall 返回值、times 的单位及子进程时间、nanosleep 的信号中断和参数验证仍需分别验证；gettimeofday 使用单调时间。五项基本评分成功不表示这些语义或错误路径已完整实现。exec 只修复不存在文件路径，其他失败并非事务性回滚；尚未验证 LoongArch64。

AI 辅助检查源码与既有未提交状态，编译官方测例，运行基线和专项回归、核对日志及生成本文；未修改官方测试及内核。结果和限制需人工审核。
