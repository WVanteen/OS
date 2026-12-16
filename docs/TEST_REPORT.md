# 测试结果汇总

> 2026-12-15 TASK-04D-3：隔离诊断复现 brk/fork 联合 panic，确认空页表帧切分连续空闲区；另有多页释放独立实验。见 [诊断记录](testing/MEMORY_ALLOCATION_DIAGNOSIS.md)。

> 2026-12-15 TASK-04D-2B：非法 wait4/clone、存活子进程及无意外子进程专项通过；指定五项回归通过。见 [记录](testing/PROCESS_ARGUMENTS.md)。

> 2026-12-15 TASK-04D-2A：clone 4/4、fork 3/3 及父子 PID、指定 PID WNOHANG、重复等待专项通过；每项任务退出码来自独立 info 运行。完整 27 项本轮未重跑。详见 [记录](testing/WAIT_YIELD_REGRESSION.md)。

> 2026-12-14 TASK-04C：进程边界专项发现父 PID、指定 PID WNOHANG、非法 wait4 参数和 clone flags 问题；重复等待 16 次通过。详见 [专项报告](testing/PROCESS_BOUNDARY.md)。本轮未重跑 basic。

> 当前结果（2026-12-14）：27/32 程序、82/102 声明项有通过证据，已执行 82/82；七次构建，非单次 27 项。详见 [TASK-04A 精简证据](testing/evidence/2026-12-14-task-04a.md)。

> 历史结果（2026-12-03）：第三批 dup、dup2、pipe 原始串口分别 2/2、2/2、4/4；21 项合计 61/61。详见 [第三批记录](testing/BASIC_THIRD_BATCH.md)，下文保留历史结果。

> 历史结果：`LOG=off` 本地 QEMU 原始串口直接评分 53/53；下文保留此前有诊断输出时的历史记录，详见 [日志兼容记录](testing/LOG_OUTPUT_COMPAT.md)。

参考测试版本 `pre-2025` / `8b58dd16d26d30f7c74d48d5832d870d3051b703`；评分项来自对应 `basic/user/src/oscomp/*_test.py` 的声明，详情及评分器差异见 [basic 审查](audits/BASIC_TEST_AUDIT.md)。测试环境为 RISC-V64、QEMU 10.0.2、FAT32；[第一批记录](testing/BASIC_FIRST_BATCH.md)描述构建命令、镜像和运行。TASK-04A 重新编译了 27 个用户 ELF，并复用本机 FAT 镜像制作工具；尚未证明从干净克隆复现。

下表为固定版本的 32 个程序。2026-12-14 当前源码本地 FAT32 共验证 27/32 程序、82/102 声明判定项，已执行 82/82 通过：21 程序在同一内核运行，其余六项分别重新构建并单独运行。结果不是同一内核的 27 项联合运行，也不是项目完成度或比赛成绩；见 [TASK-04A 精简证据](testing/evidence/2026-12-14-task-04a.md)。五项未验证只表示本轮未执行。2026-12-03 第二批曾因日志干扰产生较低原始判分，历史过程见 [第二批](testing/BASIC_SECOND_BATCH.md)。

| 序号 | 程序 | 声明判定项 | 本地 RISC-V64 结果 |
| ---: | --- | ---: | --- |
| 1 | `brk` | 3 | 原始串口 3/3 |
| 2 | `chdir` | 3 | 原始串口 3/3 |
| 3 | `clone` | 4 | 原始串口 4/4 |
| 4 | `close` | 2 | 原始串口 2/2 |
| 5 | `dup2` | 2 | 原始串口 2/2 |
| 6 | `dup` | 2 | 原始串口 2/2 |
| 7 | `execve` | 3 | 未验证 |
| 8 | `exit` | 2 | 原始串口 2/2 |
| 9 | `fork` | 3 | 原始串口 3/3 |
| 10 | `fstat` | 3 | 原始串口 3/3 |
| 11 | `getcwd` | 2 | 原始串口 2/2 |
| 12 | `getdents` | 5 | 原始串口 5/5 |
| 13 | `getpid` | 3 | 原始串口 3/3 |
| 14 | `getppid` | 2 | 原始串口 2/2 |
| 15 | `gettimeofday` | 3 | 原始串口 3/3 |
| 16 | `mkdir_` | 3 | 原始串口 3/3 |
| 17 | `mmap` | 3 | 未验证 |
| 18 | `mount` | 5 | 未验证 |
| 19 | `munmap` | 4 | 未验证 |
| 20 | `openat` | 4 | 原始串口 4/4 |
| 21 | `open` | 3 | 原始串口 3/3 |
| 22 | `pipe` | 4 | 原始串口 4/4 |
| 23 | `read` | 3 | 原始串口 3/3 |
| 24 | `sleep` | 2 | 原始串口 2/2 |
| 25 | `times` | 6 | 原始串口 6/6 |
| 26 | `umount` | 5 | 未验证 |
| 27 | `uname` | 2 | 原始串口 2/2 |
| 28 | `unlink` | 2 | 原始串口 2/2 |
| 29 | `wait` | 4 | 原始串口 4/4 |
| 30 | `waitpid` | 4 | 原始串口 4/4 |
| 31 | `write` | 2 | 原始串口 2/2 |
| 32 | `yield` | 4 | 原始串口 4/4 |

`test_echo` 仅为 execve 辅助程序，不计入 32 项。LoongArch64 尚无内核测例验证；未记录性能结果。

brk 边界、非法请求、扩容回滚与清零，fork 堆隔离及 exec 成功/缺失文件失败路径见 [exec 回归](development/BRK_EXEC_REGRESSION.md)；ENOSYS 已定义未分发、未知和超大号见 [分发修复](development/SYSCALL_DISPATCH_FIX.md)。这些专项不是对应官方全部测例通过。当前 FAT32 选择性运行未验证完整 EXT4、测试组脚本和官方评测机；评分器版本对应、exec 其他失败和 LoongArch64 均待确认。

可随仓库审阅的 [精简证据](testing/evidence/2026-12-03-basic-first.md)列出原始日志位置和摘要；原始日志、复现实验命令及镜像在本机 `build/basic-first/`，被忽略且可能不在其他机器上。

后续更新（2026-12-03）：采用 `LOG=off` 的评测构建后，QEMU 原始串口文件直接交给固定评分器，第一批 25/25、第二批 28/28，合计 53/53；无需本地日志过滤。此前去诊断结果及两批 41/53 为历史诊断记录；该 41/53 的输入实际已去除 ANSI。故障注入和两种日志模式见 [专项记录](testing/LOG_OUTPUT_COMPAT.md) 与 [精简证据](testing/evidence/2026-12-03-log-compat.md)。
