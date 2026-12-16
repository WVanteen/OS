# TASK-01：Starry-next 系统调用静态审查

> 2026-12-15 TASK-04D-2B：非法 wait4/clone 参数、存活子进程保护及非法 clone 后无可等待子进程的专项通过；完整 Linux 语义仍未覆盖。见 [测试记录](../testing/PROCESS_ARGUMENTS.md)。

> 2026-12-15 TASK-04D-2A：修复 TASK-04D 等待路径的调度让出回归；clone、fork 及三项进程边界专项通过，完整 27 项未重跑。见 [测试记录](../testing/WAIT_YIELD_REGRESSION.md)。

> 2026-12-14 TASK-04C 实测：子进程 getppid 错误、指定 PID WNOHANG 超时、无效 wait options panic、非法 clone 组合创建子任务及内核未识别 clone 位 panic；16 次重复等待通过。见 [专项报告](../testing/PROCESS_BOUNDARY.md)，下方历史矩阵保留原貌。

> 当前验证补充（2026-12-14，TASK-04A）：当前 RISC-V64 分发仍为 33 项（另有仅 x86_64 的 arch_prctl）；第四批 clone、fork、exit、wait、waitpid、yield 官方程序在已有实现上单独运行通过 21/21，连同历史 21 项为七次构建累计 82/82。证据与源码绑定见 [测试摘要](../testing/evidence/2026-12-14-task-04a.md)。不表示相应调用完整符合 Linux 语义；下文矩阵保留 2026-12-03 审查时的状态。

> 覆盖及实现更新（2026-12-03，FIX-005 / TEST-006）：dup3、pipe2 参数校验、FD 替换与管道基础语义已局部修复；21 项原始串口 61/61，限制见 [第三批记录](../testing/BASIC_THIRD_BATCH.md)。下文保留历史审查。

> 覆盖更新（2026-12-03）：评测模式下本地 18 项原始串口直接评分 53/53，范围及限制见 [日志兼容记录](../testing/LOG_OUTPUT_COMPAT.md)。下文仍为历史审查。

> 覆盖更新（2026-12-03，TEST-004 / FIX-003）：第二批本地回归的原始判分受内核日志干扰，去诊断行后 28/28；相对目录 FD 查找能力已修复。详见 [第二批记录](../testing/BASIC_SECOND_BATCH.md)，下文保留历史结论。

> 覆盖更新（2026-12-03）：RISC-V64 本地 basic 的 getppid、uname、getcwd、times、sleep 已直接通过，判分及局限见 [BASIC_FIRST_BATCH.md](../testing/BASIC_FIRST_BATCH.md)。下文矩阵保留审查时的历史测试状态和静态实现判断。

> 后续更新（2026-12-03）：下文是修复前的历史审查。异常编号现已改为返回 `-ENOSYS`，不再按原路径退出任务或 panic；验证及本次代码改动见 [SYSCALL_DISPATCH_FIX.md](../development/SYSCALL_DISPATCH_FIX.md)。339 项编号、33 项分发等其余统计口径不变。

审查日期：2026-12-03。团队仓库 HEAD `2ccc28a`；原始 Starry-next 基线 `4c6903790285a39e6f29933c63739f8185a18b8a`；`acf7281` 为团队 brk 增量。审查开始时 `main` 工作区干净。本文件不代表 Linux ABI 完整性认证，也不代表本轮执行了测试。

## 范围、口径与证据

- 以当前 `src/starry-next/src/syscall_imp/mod.rs` 的 `handle_syscall` 为分发范围，号表采用 `vendor/syscalls/src/arch/riscv64.rs` 的显式枚举项。按名称和数值逐项计数；RISC-V64 编号表不包含 x86_64 专用 `arch_prctl`。编号空洞、Linux 其他版本未出现在该表的号码不计入定义数；本表并非所有历史 Linux 系统调用的合集。
- 功能模块以当前系统调用用途归类；对未分发号仅对常见名称粗分，其余归“其他/待细分”，不凭名称认定其可用。分发与号表按名称去重。`uspace`、fd、multitask、网络等 feature 和目标架构影响实际路径；下列数量针对已验证的 RISC-V64 Starry-next 构建，非所有 feature 组合。
- “已实现”仅指存在可执行的实际功能，不保证 Linux 完整语义；存在源码明确限制或重要语义缺口记“部分实现”；固定成功的 ioctl 记“占位实现”；号表中未接入分发记“未实现”，即使 POSIX 层有同名函数也不能由用户 syscall 到达。风险或证据不足需后续复核，不因单个正常路径证明全面兼容。
- 测试通过证据只计直接记录的四项官方测例。clone、wait4 在 fork 堆回归中只覆盖特定路径，记“部分验证”。其余标“尚未验证”表示本次审查未找到可追溯、足以确认该 syscall 的记录，并非断言从未测试。测试证据位于被忽略的 `build/`，新克隆不能获得。

## 调用与错误处理

RISC-V 用户 `ecall` → `arceos/modules/axhal/src/arch/riscv/trap.S` 保存寄存器并调用 `riscv_trap_handler` → `trap.rs:39` 的 `UserEnvCall`（`uspace` feature）从 a7 取编号 → `arceos/modules/axhal/src/trap.rs` 的 `SYSCALL` 分布式注册表 → `src/syscall_imp/mod.rs:47` 的 `handle_syscall`；`context.rs:59` 起的 `arg0`–`arg5` 对应 a0–a5，返回值写回 a0，sepc 加 4 后 `sret`。页故障、时钟中断走相应 trap 分支；未处理页故障会 panic。

`syscall_body!` 将 LinuxError 转为负错误号；并非所有处理器采用该宏：部分路径返回 -1、getcwd 使用指针式返回、brk 返回当前 break。尤其要区分：对**枚举中但未分发**的编号，默认分支 `axtask::exit(LinuxError::ENOSYS as _)` 结束当前任务，而不是返回 `-ENOSYS`；**不在枚举中的编号**先经 `Sysno::from`，`vendor/syscalls/src/arch/macros.rs:149` 的转换会 panic。传入编号先截为 u32。

`axhal/src/arch/mod.rs` 仅选择 x86_64、RISC-V、AArch64，vendor Sysno 架构导出也无 LoongArch64；`src/task.rs:99` 的 clone 直接访问 `sepc` 等架构结构。因此当前不能把架构无关的 syscall 逻辑视作 LoongArch64 支持。RISC-V 表中所有未接入项的架构状态“当前不支持”特指本次 RISC-V 分发，而不排除其他架构上另有实现。

## brk 与测试证据

`src/syscall_imp/mm/mod.rs:5` → `AddrSpace::set_program_break`（`arceos/modules/axmm/src/aspace.rs:74`）；`src/mm.rs:29` 装载 ELF 后初始化堆，`aspace.rs:381` 克隆地址空间复制 break，`src/task.rs:302` exec 清除并重新装载。官方单测 `build/starry-brk-impl/final/official/judge.log`：write 2/2、getpid 3/3、gettimeofday 3/3、brk 3/3；对应 `serial-plain.log` 和 `qemu.status`。`final/boundary/qemu.log` 有 `BRK BOUNDARY PASS`；`final/fork/boundary.c`、`qemu.log` 和 status 有 `FORK HEAP PASS`，结合官方用户库 `basic/user/lib/syscall.c:48,66` 可确认只覆盖 clone/wait4 特定路径。brk 的 exec 生命周期独立回归尚未完成。

## 统计

- RISC-V64 号表定义 **339**；已分发 **33**；定义但未分发 **306**。额外有 x86_64 条件分发 `arch_prctl`，不计入 RISC-V64 合计。
- 状态（含全部号表）：已实现 7、部分实现 25、占位实现 1、未实现 306、待确认 0。已分发中存在明确限制或占位 26 项；另有 306 项尚无分发。此计数不等于全部潜在缺陷数。
- 测试：已有测试通过证据 4；部分验证 2；已有测试失败证据 0；尚未验证 333。统计为本审查覆盖的日志证据，并不宣称不存在其他日志或历史失败。
- 功能模块（全部号表，未分发项仅作名称粗分）：信号处理 13、其他/待细分 15、内存管理 31、文件与目录 71、文件描述符 20、文件读写 26、时间与时钟 29、系统信息 37、网络通信 19、进程与线程 50、进程间通信 28。
- 已分发模块：内存管理 3、文件与目录 8、文件描述符 4、文件读写 3、时间与时钟 4、系统信息 1、进程与线程 9、进程间通信 1；网络和信号在本分发入口为 0。

## 矩阵

“分发入口”中的行号相对 `src/starry-next/src/syscall_imp/mod.rs`。未分发项的源码列指向编号定义，默认分支及测试状态适用上面的共同说明；其他来源中的同名 POSIX 函数不代表已接入。`架构无关实现，目标架构尚未验证` 仅指业务层未直接使用架构寄存器，仍依赖目标的 trap、内存和驱动实现。测试范围内其他未运行的测试项不视为失败。

| 系统调用 | RISC-V64 号 | 功能模块 | 分发入口 | 实现函数 | 源码路径及行号 | 实现状态 | 测试状态 | 架构支持 | 已知限制 |
| --- | ---: | --- | --- | --- | --- | --- | --- | --- | --- |
| io_setup | 0 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:8` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_destroy | 1 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:10` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_submit | 2 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:12` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_cancel | 3 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:14` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_getevents | 4 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:16` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setxattr | 5 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:18` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lsetxattr | 6 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:20` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fsetxattr | 7 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:22` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getxattr | 8 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:24` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lgetxattr | 9 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:26` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fgetxattr | 10 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:28` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| listxattr | 11 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:30` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| llistxattr | 12 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:32` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| flistxattr | 13 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:34` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| removexattr | 14 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:36` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lremovexattr | 15 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:38` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fremovexattr | 16 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:40` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getcwd | 17 | 文件与目录 | `handle_syscall`:69 | `sys_getcwd` | `src/starry-next/src/syscall_imp/fs/fs.rs:5` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 返回缓冲区指针，Linux syscall 期望长度；空指针行为不同 |
| lookup_dcookie | 18 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:44` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| eventfd2 | 19 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:46` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| epoll_create1 | 20 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:48` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| epoll_ctl | 21 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:50` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| epoll_pwait | 22 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:52` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| dup | 23 | 文件描述符 | `handle_syscall`:70 | `sys_dup` | `src/starry-next/src/syscall_imp/fs/fd_ops.rs:5` | 已实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 复制 FD 表引用 |
| dup3 | 24 | 文件描述符 | `handle_syscall`:71 | `sys_dup3` | `src/starry-next/src/syscall_imp/fs/fd_ops.rs:9` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 调用 dup2；忽略 flags，目标已打开及相同 FD 语义不完整 |
| fcntl | 25 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:58` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| inotify_init1 | 26 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:60` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| inotify_add_watch | 27 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:62` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| inotify_rm_watch | 28 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:64` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ioctl | 29 | 文件描述符 | `handle_syscall`:61 | `sys_ioctl` | `src/starry-next/src/syscall_imp/fs/ctl.rs:18` | 占位实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 忽略参数并固定返回 0 |
| ioprio_set | 30 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:68` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ioprio_get | 31 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:70` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| flock | 32 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:72` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mknodat | 33 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:74` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mkdirat | 34 | 文件与目录 | `handle_syscall`:83 | `sys_mkdirat` | `src/starry-next/src/syscall_imp/fs/ctl.rs:42` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 相对 dirfd 限制；mode 未实现 |
| unlinkat | 35 | 文件与目录 | `handle_syscall`:93 | `sys_unlinkat` | `src/starry-next/src/syscall_imp/fs/ctl.rs:283` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 依赖硬链接管理器；flags 和错误处理有限 |
| symlinkat | 36 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:80` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| linkat | 37 | 文件与目录 | `handle_syscall`:87 | `sys_linkat` | `src/starry-next/src/syscall_imp/fs/ctl.rs:248` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 使用硬链接管理器；flags 不支持 |
| renameat | 38 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:84` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| umount2 | 39 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:86` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mount | 40 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:88` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pivot_root | 41 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:90` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| nfsservctl | 42 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:92` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| statfs | 43 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:94` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fstatfs | 44 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:96` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| truncate | 45 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:98` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ftruncate | 46 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:100` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fallocate | 47 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:102` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| faccessat | 48 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:104` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| chdir | 49 | 文件与目录 | `handle_syscall`:82 | `sys_chdir` | `src/starry-next/src/syscall_imp/fs/ctl.rs:25` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 错误统一返回 -1 |
| fchdir | 50 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:108` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| chroot | 51 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:110` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fchmod | 52 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:112` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fchmodat | 53 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:114` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fchownat | 54 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:116` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fchown | 55 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:118` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| openat | 56 | 文件与目录 | `handle_syscall`:85 | `sys_openat` | `src/starry-next/src/syscall_imp/fs/io.rs:17` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 部分 open flags 和 mode 不支持；部分错误返回 -1 |
| close | 57 | 文件描述符 | `handle_syscall`:81 | `sys_close` | `src/starry-next/src/syscall_imp/fs/fd_ops.rs:13` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 0–2 直接返回成功而未关闭 |
| vhangup | 58 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:124` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pipe2 | 59 | 进程间通信 | `handle_syscall`:80 | `sys_pipe2` | `src/starry-next/src/syscall_imp/pipe.rs:5` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 创建管道但未传递 flags |
| quotactl | 60 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:128` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getdents64 | 61 | 文件与目录 | `handle_syscall`:86 | `sys_getdents64` | `src/starry-next/src/syscall_imp/fs/ctl.rs:157` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 借输入缓冲区推断偏移，非标准目录项布局及错误处理 |
| lseek | 62 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:132` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| read | 63 | 文件读写 | `handle_syscall`:50 | `sys_read` | `src/starry-next/src/syscall_imp/fs/io.rs:5` | 已实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | FD 表读取；用户缓冲区未统一校验 |
| write | 64 | 文件读写 | `handle_syscall`:51 | `sys_write` | `src/starry-next/src/syscall_imp/fs/io.rs:9` | 已实现 | 已有测试通过证据 | RISC-V64已有实际运行验证 | FD 表写入；用户缓冲区未统一校验 |
| readv | 65 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:138` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| writev | 66 | 文件读写 | `handle_syscall`:62 | `sys_writev` | `src/starry-next/src/syscall_imp/fs/io.rs:13` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 逐项相加返回值，错误和短写处理不完整 |
| pread64 | 67 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:142` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pwrite64 | 68 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:144` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| preadv | 69 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:146` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pwritev | 70 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:148` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sendfile | 71 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:150` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pselect6 | 72 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:152` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ppoll | 73 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:154` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| signalfd4 | 74 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:156` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| vmsplice | 75 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:158` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| splice | 76 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:160` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| tee | 77 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:162` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| readlinkat | 78 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:164` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fstatat | 79 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:166` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fstat | 80 | 文件与目录 | `handle_syscall`:95 | `sys_fstat` | `src/starry-next/src/syscall_imp/fs/ctl.rs:379` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 部分元数据固定，错误统一返回 -1 |
| sync | 81 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:170` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fsync | 82 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:172` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fdatasync | 83 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:174` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sync_file_range2 | 84 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:176` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timerfd_create | 85 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:178` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timerfd_settime | 86 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:180` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timerfd_gettime | 87 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:182` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| utimensat | 88 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:184` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| acct | 89 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:186` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| capget | 90 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:188` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| capset | 91 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:190` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| personality | 92 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:192` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| exit | 93 | 进程与线程 | `handle_syscall`:67 | `sys_exit` | `src/starry-next/src/syscall_imp/task/thread.rs:41` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | clear_child_tid 未验证地址且缺少 futex 唤醒 |
| exit_group | 94 | 进程与线程 | `handle_syscall`:102 | `sys_exit_group` | `src/starry-next/src/syscall_imp/task/thread.rs:55` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 仅退出当前任务 |
| waitid | 95 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:198` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| set_tid_address | 96 | 进程与线程 | `handle_syscall`:100 | `sys_set_tid_address` | `src/starry-next/src/syscall_imp/task/thread.rs:63` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 登记地址；退出时 futex 唤醒缺失 |
| unshare | 97 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:202` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex | 98 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:204` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| set_robust_list | 99 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:206` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| get_robust_list | 100 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:208` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| nanosleep | 101 | 时间与时钟 | `handle_syscall`:64 | `sys_nanosleep` | `src/starry-next/src/syscall_imp/task/schedule.rs:7` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 缺少信号唤醒；参数检查有限 |
| getitimer | 102 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:212` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setitimer | 103 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:214` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| kexec_load | 104 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:216` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| init_module | 105 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:218` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| delete_module | 106 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:220` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_create | 107 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:222` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_gettime | 108 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:224` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_getoverrun | 109 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:226` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_settime | 110 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:228` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_delete | 111 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:230` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_settime | 112 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:232` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_gettime | 113 | 时间与时钟 | `handle_syscall`:101 | `sys_clock_gettime` | `src/starry-next/src/syscall_imp/time.rs:8` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 仅 realtime 和 monotonic |
| clock_getres | 114 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:236` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_nanosleep | 115 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:238` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| syslog | 116 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:240` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ptrace | 117 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:242` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_setparam | 118 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:244` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_setscheduler | 119 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:246` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_getscheduler | 120 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:248` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_getparam | 121 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:250` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_setaffinity | 122 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:252` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_getaffinity | 123 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:254` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_yield | 124 | 进程与线程 | `handle_syscall`:63 | `sys_sched_yield` | `src/starry-next/src/syscall_imp/task/schedule.rs:3` | 已实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 依赖 multitask 配置 |
| sched_get_priority_max | 125 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:258` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_get_priority_min | 126 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:260` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_rr_get_interval | 127 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:262` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| restart_syscall | 128 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:264` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| kill | 129 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:266` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| tkill | 130 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:268` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| tgkill | 131 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:270` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sigaltstack | 132 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:272` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigsuspend | 133 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:274` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigaction | 134 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:276` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigprocmask | 135 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:278` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigpending | 136 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:280` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigtimedwait | 137 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:282` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigqueueinfo | 138 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:284` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigreturn | 139 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:286` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setpriority | 140 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:288` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getpriority | 141 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:290` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| reboot | 142 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:292` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setregid | 143 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:294` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setgid | 144 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:296` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setreuid | 145 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:298` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setuid | 146 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:300` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setresuid | 147 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:302` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getresuid | 148 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:304` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setresgid | 149 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:306` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getresgid | 150 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:308` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setfsuid | 151 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:310` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setfsgid | 152 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:312` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| times | 153 | 时间与时钟 | `handle_syscall`:97 | `sys_times` | `src/starry-next/src/syscall_imp/time.rs:16` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 子进程时间复用当前进程；指针和单位需核实 |
| setpgid | 154 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:316` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getpgid | 155 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:318` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getsid | 156 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:320` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setsid | 157 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:322` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getgroups | 158 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:324` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setgroups | 159 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:326` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| uname | 160 | 系统信息 | `handle_syscall`:94 | `sys_uname` | `src/starry-next/src/syscall_imp/system_info.rs:38` | 部分实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 返回硬编码字段，machine 非实际架构 |
| sethostname | 161 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:330` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setdomainname | 162 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:332` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getrlimit | 163 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:334` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setrlimit | 164 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:336` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getrusage | 165 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:338` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| umask | 166 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:340` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| prctl | 167 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:342` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getcpu | 168 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:344` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| gettimeofday | 169 | 时间与时钟 | `handle_syscall`:68 | `sys_get_time_of_day` | `src/starry-next/src/syscall_imp/time.rs:12` | 部分实现 | 已有测试通过证据 | RISC-V64已有实际运行验证 | 使用单调时钟而非日历时间；忽略 timezone，指针未检查 |
| settimeofday | 170 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:348` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| adjtimex | 171 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:350` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getpid | 172 | 进程与线程 | `handle_syscall`:65 | `sys_getpid` | `src/starry-next/src/syscall_imp/task/thread.rs:29` | 已实现 | 已有测试通过证据 | RISC-V64已有实际运行验证 | 读取 proc_id |
| getppid | 173 | 进程与线程 | `handle_syscall`:66 | `sys_getppid` | `src/starry-next/src/syscall_imp/task/thread.rs:35` | 已实现 | 尚未验证 | 架构无关实现，目标架构尚未验证 | 读取 parent_id；父子维护需复核 |
| getuid | 174 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:356` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| geteuid | 175 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:358` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getgid | 176 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:360` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getegid | 177 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:362` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| gettid | 178 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:364` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sysinfo | 179 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:366` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_open | 180 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:368` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_unlink | 181 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:370` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_timedsend | 182 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:372` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_timedreceive | 183 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:374` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_notify | 184 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:376` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_getsetattr | 185 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:378` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| msgget | 186 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:380` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| msgctl | 187 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:382` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| msgrcv | 188 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:384` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| msgsnd | 189 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:386` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| semget | 190 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:388` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| semctl | 191 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:390` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| semtimedop | 192 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:392` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| semop | 193 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:394` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| shmget | 194 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:396` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| shmctl | 195 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:398` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| shmat | 196 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:400` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| shmdt | 197 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:402` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| socket | 198 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:404` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| socketpair | 199 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:406` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| bind | 200 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:408` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| listen | 201 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:410` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| accept | 202 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:412` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| connect | 203 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:414` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getsockname | 204 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:416` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getpeername | 205 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:418` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sendto | 206 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:420` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| recvfrom | 207 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:422` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setsockopt | 208 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:424` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getsockopt | 209 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:426` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| shutdown | 210 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:428` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sendmsg | 211 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:430` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| recvmsg | 212 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:432` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| readahead | 213 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:434` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| brk | 214 | 内存管理 | `handle_syscall`:52 | `sys_brk` | `src/starry-next/src/syscall_imp/mm/mod.rs:5` | 已实现 | 已有测试通过证据 | RISC-V64已有实际运行验证 | 地址空间堆边界及按页映射；exec 生命周期回归未完成 |
| munmap | 215 | 内存管理 | `handle_syscall`:96 | `sys_munmap` | `src/starry-next/src/syscall_imp/mm/mmap.rs:140` | 部分实现 | 尚未验证 | 存在架构相关依赖 | 页对齐及错误边界语义待确认 |
| mremap | 216 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:440` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| add_key | 217 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:442` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| request_key | 218 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:444` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| keyctl | 219 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:446` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clone | 220 | 进程与线程 | `handle_syscall`:72 | `sys_clone` | `src/starry-next/src/syscall_imp/task/task.rs:8` | 部分实现 | 部分验证 | RISC-V64已有实际运行验证 | flags 未实际控制共享；ptid、tls、ctid 被忽略；RISC-V trapframe 依赖 |
| execve | 221 | 进程与线程 | `handle_syscall`:84 | `sys_execve` | `src/starry-next/src/syscall_imp/task/task.rs:68` | 部分实现 | 尚未验证 | 存在架构相关依赖 | 多级路径和 argv/envp 不支持；共享地址空间不支持 |
| mmap | 222 | 内存管理 | `handle_syscall`:53 | `sys_mmap` | `src/starry-next/src/syscall_imp/mm/mmap.rs:61` | 部分实现 | 尚未验证 | 存在架构相关依赖 | flags 校验、共享语义及文件映射受限 |
| fadvise64 | 223 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:454` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| swapon | 224 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:456` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| swapoff | 225 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:458` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mprotect | 226 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:460` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| msync | 227 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:462` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mlock | 228 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:464` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| munlock | 229 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:466` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mlockall | 230 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:468` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| munlockall | 231 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:470` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mincore | 232 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:472` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| madvise | 233 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:474` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| remap_file_pages | 234 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:476` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mbind | 235 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:478` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| get_mempolicy | 236 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:480` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| set_mempolicy | 237 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:482` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| migrate_pages | 238 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:484` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| move_pages | 239 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:486` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_tgsigqueueinfo | 240 | 信号处理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:488` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| perf_event_open | 241 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:490` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| accept4 | 242 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:492` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| recvmmsg | 243 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:494` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| riscv_hwprobe | 258 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:496` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| riscv_flush_icache | 259 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:498` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| wait4 | 260 | 进程与线程 | `handle_syscall`:79 | `sys_wait4` | `src/starry-next/src/syscall_imp/task/task.rs:36` | 部分实现 | 部分验证 | RISC-V64已有实际运行验证 | 仅 pid/status/options；rusage 未传递；非法 flags 可 panic |
| prlimit64 | 261 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:502` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fanotify_init | 262 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:504` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fanotify_mark | 263 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:506` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| name_to_handle_at | 264 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:508` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| open_by_handle_at | 265 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:510` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_adjtime | 266 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:512` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| syncfs | 267 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:514` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| setns | 268 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:516` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sendmmsg | 269 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:518` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| process_vm_readv | 270 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:520` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| process_vm_writev | 271 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:522` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| kcmp | 272 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:524` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| finit_module | 273 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:526` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_setattr | 274 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:528` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_getattr | 275 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:530` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| renameat2 | 276 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:532` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| seccomp | 277 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:534` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| getrandom | 278 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:536` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| memfd_create | 279 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:538` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| bpf | 280 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:540` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| execveat | 281 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:542` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| userfaultfd | 282 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:544` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| membarrier | 283 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:546` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mlock2 | 284 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:548` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| copy_file_range | 285 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:550` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| preadv2 | 286 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:552` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pwritev2 | 287 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:554` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pkey_mprotect | 288 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:556` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pkey_alloc | 289 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:558` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pkey_free | 290 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:560` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| statx | 291 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:562` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_pgetevents | 292 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:564` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rseq | 293 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:566` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| kexec_file_load | 294 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:568` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_gettime64 | 403 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:570` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_settime64 | 404 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:572` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_adjtime64 | 405 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:574` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_getres_time64 | 406 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:576` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clock_nanosleep_time64 | 407 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:578` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_gettime64 | 408 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:580` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timer_settime64 | 409 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:582` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timerfd_gettime64 | 410 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:584` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| timerfd_settime64 | 411 | 时间与时钟 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:586` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| utimensat_time64 | 412 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:588` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pselect6_time64 | 413 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:590` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| ppoll_time64 | 414 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:592` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_pgetevents_time64 | 416 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:594` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| recvmmsg_time64 | 417 | 网络通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:596` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_timedsend_time64 | 418 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:598` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mq_timedreceive_time64 | 419 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:600` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| semtimedop_time64 | 420 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:602` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| rt_sigtimedwait_time64 | 421 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:604` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex_time64 | 422 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:606` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| sched_rr_get_interval_time64 | 423 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:608` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pidfd_send_signal | 424 | 其他/待细分 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:610` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_uring_setup | 425 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:612` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_uring_enter | 426 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:614` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| io_uring_register | 427 | 文件读写 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:616` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| open_tree | 428 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:618` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| move_mount | 429 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:620` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fsopen | 430 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:622` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fsconfig | 431 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:624` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fsmount | 432 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:626` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fspick | 433 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:628` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pidfd_open | 434 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:630` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| clone3 | 435 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:632` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| close_range | 436 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:634` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| openat2 | 437 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:636` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| pidfd_getfd | 438 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:638` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| faccessat2 | 439 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:640` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| process_madvise | 440 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:642` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| epoll_pwait2 | 441 | 文件描述符 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:644` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| mount_setattr | 442 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:646` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| quotactl_fd | 443 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:648` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| landlock_create_ruleset | 444 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:650` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| landlock_add_rule | 445 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:652` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| landlock_restrict_self | 446 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:654` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| memfd_secret | 447 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:656` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| process_mrelease | 448 | 进程与线程 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:658` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex_waitv | 449 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:660` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| set_mempolicy_home_node | 450 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:662` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| cachestat | 451 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:664` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| fchmodat2 | 452 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:666` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| map_shadow_stack | 453 | 内存管理 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:668` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex_wake | 454 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:670` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex_wait | 455 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:672` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| futex_requeue | 456 | 进程间通信 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:674` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| statmount | 457 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:676` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| listmount | 458 | 文件与目录 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:678` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lsm_get_self_attr | 459 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:680` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lsm_set_self_attr | 460 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:682` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |
| lsm_list_modules | 461 | 系统信息 | 默认分支:103 | 无 | `src/starry-next/vendor/syscalls/src/arch/riscv64.rs:684` | 未实现 | 尚未验证 | 当前不支持 | 编号已定义，未接入分发；落入默认退出分支 |

### 其他架构条件分支

`arch_prctl` 仅 `#[cfg(target_arch = "x86_64")]`，x86_64 号 158，`src/syscall_imp/mod.rs:98` → `src/syscall_imp/task/thread.rs:72`；**部分实现**（仅部分 FS/GS 操作、其余 `ENOSYS`、用户指针未验证），测试状态尚未验证，RISC-V64 与 LoongArch64 当前不支持。此项不计入上方 339 项统计。

## 主要依赖和风险

- 多数处理器直接将用户地址转引用或 slice，缺少统一的范围、权限及生命周期检查；无效地址可能导致内核异常。`gettimeofday`、`times`、`uname`、`pipe2` 等是具体例子。
- `execve` 对 argv/envp、多级路径和共享地址空间有限制，并在重建前先清除旧映射；失败恢复与 brk exec 生命周期需独立验证。`clone` 和 `wait4` 决定 fork/exec/wait 测例，当前 clone flags、TLS、TID 未完整实现。父进程关系和 FD 表复制也应复核。
- `fcntl`、`lseek` 及 socket 等 POSIX 层存在函数（见 `arceos/api/arceos_posix_api/src/imp/`），但 dispatcher 没有接入；网络设备初始化不等于 socket 系统调用可用。信号、futex、mount 等分发缺失会影响后续用户程序和完整测例。
- 文件依赖 FD 表、文件系统和硬链接管理器；close 标准 FD、dup3、getdents64、openat 等存在明确限制。内存 mmap/munmap、缺页、brk 和用户缓冲区共同影响大量系统调用。
- `gettimeofday` 返回单调时间而非通常的墙上时钟；时间字段、错误号、ABI 布局及跨架构时钟需进一步检查。
- 如要完成 LoongArch64，需要首先建立架构 trap、寄存器 ABI、上下文和页表/平台支持，并建立对应 syscall 号表与构建测试；不应仅复用 RISC-V 号表或因代码可编译认定支持。

本任务只做静态审查及既有日志核对，不给出开发优先级；后续应结合官方测例梳理、逐项 ABI 检查和独立运行证据，尤其补足 brk exec、错误路径及用户指针测试。

## 任务进度与 AI 辅助开发记录

- 2026-12-03，TASK-01：检查 `main`、`2ccc28a`、当前分发与 RISC-V64 号表，逐项对照源码及既有日志；新增本审查文档。未修改内核，也未执行新的功能或官方测例。
- AI 辅助范围：检索并整理源码调用链、构建矩阵、计算统计和归纳风险；功能状态是基于静态证据的初步判断，模块粗分类、依赖语义和计数仍需人工审核，不能替代后续测试或代码评审。
