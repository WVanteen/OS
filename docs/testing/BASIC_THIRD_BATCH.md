# 第三批：文件描述符与管道

日期 2026-12-03；FIX-005 / TEST-006，开发人员、Git commit 待填写，人工审核待完成。HEAD `2ba5b66` 加此前未提交更改；官方源码 `pre-2025` / `8b58dd16d26d30f7c74d48d5832d870d3051b703`；Linux 参考见 [设计记录](../research/LINUX_FD_PIPE.md)。

## 官方基线

`dup.c` → `dup` 23；`dup2.c` 用户库 → `dup3` 24，flags=0；`pipe.c` 用户库 → `pipe2` 59，flags=0，另外依赖 fork/clone、read、write、close、wait4 和 exit。源码位于 `references/testsuits-for-oskernel/basic/user/src/oscomp/`，封装见 `basic/user/lib/syscall.c:222`。基线的 LOG=off 原始串口直接经固定 `test_runner.py` 判分：dup 2/2、dup2 2/2、pipe 4/4（`build/basic-third/baseline/judge.json`），QEMU 状态 0。通过不证明完整语义；协作仓库另一个 `judge_basic.py` 的 dup2 类名匹配问题仍待确认。

## 独立差分和修改

Linux `6.6.87.2-microsoft-standard-WSL2` x86_64 宿主的 `tests/fd-pipe/diff.c`、`short.c`、`more.c` 通过，使用 `timeout 5`；内核使用等价测试逻辑，Linux 的 `syscall` 错误经 errno 转回负值再比较。修改前内核在 dup3 同一 FD 应返回 EINVAL 的断言失败，随后写端仍打开且有 3 字节的短读阻塞直到 8 秒超时；日志 `build/basic-third/diff-before/qemu.raw`、`qemu.status`。基线测例本身已通过，因此这些是独立暴露的语义缺陷。

- `syscall_imp/mod.rs` 将 dup3/pipe2 flags 传给处理函数；同 FD 的 dup3 返回 EINVAL，未知标志 EINVAL，已识别但未支持的 CLOEXEC/NONBLOCK/DIRECT 明确返回 EOPNOTSUPP，不声称实现标志。并非完全等同 Linux 对合法 flags 的行为。
- `arceos_posix_api/imp/fd_ops.rs` 在同一表锁内验证旧 FD、替换目标并释放旧引用；dup2 相同 FD 先验证有效性；close 真正移除标准 FD；复制稀疏 FD 表时遍历容量而非 `count` 个索引。现有 `Arc<FileLike>` 共享偏移与对象生命周期。
- `imp/pipe.rs` 对有数据的读取及时返回、零长度立即返回，缓冲区恰好写满后返回，错误端返回 EBADF、无读端写返回 EPIPE 或已写部分长度；未实现 SIGPIPE。依然用 yield 轮询，不是完整的等待队列、PIPE_BUF 原子写或非阻塞实现。pipe2 空指针 EFAULT，但非空无效地址仍缺少通用用户内存检查。

`tests/fd-pipe/diff.c` 检查共享偏移、关闭原 FD 后引用、EBADF、dup3 同 FD/非法 flags、替换已占目标、管道数据及 EOF；`short.c` 检查写端仍打开时有数据的短读；`more.c` 检查非法端、零长度、256 字节边界、稀疏 FD fork 与 EOF、合法未支持 flags 和 EPIPE。Linux 对支持的 flags 成功，内核明确返回 -95（EOPNOTSUPP）；Linux 测试忽略 SIGPIPE 仅比较 EPIPE，内核尚不产生 SIGPIPE。HOST_LINUX 分支将 libc -1/errno 转换，未按架构数字比较 syscall。相关日志 `build/basic-third/host/*.log`；所有可阻塞测试都使用宿主或 QEMU 超时。

## 联合回归

RISC-V64、LOG=off、QEMU 10.0.2、FAT32 写时复制；固定测试评分器直接读取未经处理的 `build/basic-third/post/qemu.raw`：21 个程序 **61/61**（第一批 25、第二批 28、第三批 8），见 `post/judge.json`。brk 边界及 fork、brk exec 成功与缺失文件、ENOSYS、目录 FD 和三项新专项均输出 PASS。`LOG=info` 的 `debug/final2.raw` 记录相关用户任务退出 0 和正常关机；两个模式 QEMU status 均 0。该本地 FAT32 测试不是正式 EXT4 或比赛成绩。

前两批镜像复制并加入三项官方程序以及新专项；最终 `build/basic-third/user/final2.img` SHA-256 `a1623fd14145d7988e06d159c216660a6fc20111ab5747d8556b950a94ded4ad`，`snapshot=on`。构建及执行脚本和完整日志在被忽略的 `build/basic-third/`，不会随 Git 克隆；摘要见 [证据](evidence/2026-12-03-basic-third.md)。

本轮代码相对任务开始增量涉及五个源码文件；注意 `src/syscall_imp/mod.rs` 相对 HEAD 的计数不含此前已提交的分发修复以外的本轮两行替换。flags 在极端无效 FD 与合法但不支持 flags 同时出现时的 Linux 错误优先级、用户指针验证、SIGPIPE、调度/管道阻塞公平性、并发 close/dup 及 LoongArch64 均未充分验证。人工审核待完成。AI 辅助研究、编码、差分与回归，没有复制外部源码。
