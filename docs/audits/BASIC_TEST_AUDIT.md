# TASK-02：固定版本 basic 测例静态审查

> 当前覆盖（2026-12-14，TASK-04A）：RISC-V64 本地 FAT32 27/32 程序、82/102 声明项有通过证据；已运行 82/82。结果来自七次构建，六项进程程序使用已有实现通过；其余五项本轮未运行。详见 [精简证据](../testing/evidence/2026-12-14-task-04a.md)。下文保留审查时的历史证据并在测例行追加当前结果。

> 覆盖及实现更新（2026-12-03，FIX-005 / TEST-006）：dup3、pipe2 参数校验、FD 替换与管道基础语义已局部修复；21 项原始串口 61/61，限制见 [第三批记录](../testing/BASIC_THIRD_BATCH.md)。下文保留历史审查。

> 覆盖更新（2026-12-03）：评测模式下本地 18 项原始串口直接评分 53/53，范围及限制见 [日志兼容记录](../testing/LOG_OUTPUT_COMPAT.md)。下文仍为历史审查。

> 覆盖更新（2026-12-03，TEST-004 / FIX-003）：第二批本地回归的原始判分受内核日志干扰，去诊断行后 28/28；相对目录 FD 查找能力已修复。详见 [第二批记录](../testing/BASIC_SECOND_BATCH.md)，下文保留历史结论。

> 覆盖更新（2026-12-03）：getppid、uname、getcwd、times、sleep 在 RISC-V64 本地测例中直接通过；九项合计 25/25。详见 [BASIC_FIRST_BATCH.md](../testing/BASIC_FIRST_BATCH.md)；下文保留审查时的历史覆盖记录。

审查日期：2026-12-03；团队 HEAD `2ccc28a`。本轮未运行测例、未更改内核或参考仓库。保留未提交的 TASK-01 `docs/SYSCALL_AUDIT.md`。分析针对下列本地快照，不等同于当届赛事最终规则。

## 参考来源与版本

| 本地目录 | origin | 分支 | HEAD | 作用 |
| --- | --- | --- | --- | --- |
| `references/testsuits-for-oskernel` | https://github.com/oscomp/testsuits-for-oskernel.git | pre-2025 | `8b58dd16d26d30f7c74d48d5832d870d3051b703` | 测试程序、用户库、基础判分器、镜像脚本 |
| `references/oskernel-testsuits-cooperation` | https://github.com/oscomp/oskernel-testsuits-cooperation | master | `44fa7ac65f292580c3974a8252f533c4484ebe6b` | 测例说明、`judge/judge_basic.py` 评分器 |
| `references/os-contest-image` | https://github.com/zhouzhouyi-hub/os-contest-image.git | master | `7e6dc2a240d763993ca38ca9041d33a31a1b0fee` | 参考 Dockerfile 和工具链包 |

三个参考工作区检查时无未提交状态。两个测试/评分仓库提交不同、独立管理，未找到严格的跨仓版本锁定证据；源码内 32 个 test 方法与协作评分器对应方法按 Python AST 比较一致，但调度和输出处理存在下述差异，不能视为同一评测实现。

## 测例与统计口径

`basic/user/src/oscomp/run-all.sh:3` 的列表选中 **32 个**程序，执行顺序如下；`mkdir_` 是程序名，内部标记和评分名为 `test_mkdir`：

`brk` → `chdir` → `clone` → `close` → `dup2` → `dup` → `execve` → `exit` → `fork` → `fstat` → `getcwd` → `getdents` → `getpid` → `getppid` → `gettimeofday` → `mkdir_` → `mmap` → `mount` → `munmap` → `openat` → `open` → `pipe` → `read` → `sleep` → `times` → `umount` → `uname` → `unlink` → `wait` → `waitpid` → `write` → `yield`

33 个 `.c` 文件中，`test_echo.c` 由 execve 测例执行，是辅助程序，不是独立评分项；不要按 C 文件数加一次。CMake 扫描该目录的 C 文件，构建和执行范围不同；脚本没有按架构分支选择测试清单。32 个对应 `*_test.py` 的声明计数合计 **102 个判定项**（每项成功加 1，失败后当前测试中止）；这不是对最终比赛总分或实际可得分的保证。协作评分器也声明 32 项测试、102 个判定项，但下文列出的解析缺陷可能使其无法按声明得分。

**依赖统计口径**：直接依赖是选中 C 测试体中显式调用的用户库函数，经 `lib/syscall.c` 或 `arch/*/clone.s` 映射到的实际 syscall，包括准备/清理调用，而非只统计测例同名函数；`get_time()` 经 `sys_get_time()` 间接调用 `gettimeofday`，归入间接依赖。`printf`/`puts`/START/END 经 `stdio.c:16–32` 使用 `write`，程序入口 `lib/main.c:5` 调用 main 后 `exit`，作为公共间接依赖，失败时 `assert` → `panic` → `exit` 同理。直接与间接集合可重叠；Shell、BusyBox、动态加载器、镜像挂载的额外调用不计入确定总数。fstat 的两种架构条件分支合并后各计一项。静态调用不等于每条分支必然执行或已通过。

- 直接调用去重：**29**；间接集合（含公共运行时）：**3**；直接与间接并集：**30**（包括 RV 的 `fstat` 与 LA 的 `statx` 两个互斥条件分支）。RV 单架构为 29，LA 单架构为 29。
- 被多个测例共同依赖的 syscall（包括公共运行时）：`clone`(7)、`close`(10)、`exit`(32)、`fstat`(3)、`getcwd`(2)、`getpid`(2)、`gettimeofday`(2)、`mkdirat`(2)、`mmap`(2)、`mount`(2)、`munmap`(2)、`openat`(10)、`read`(3)、`sched_yield`(2)、`statx`(3)、`umount2`(2)、`wait4`(7)、`write`(32)。

## 执行、ABI 和评分机制

- `Makefile.sub:17` 调用 `basic/user/Makefile` 和 CMake；复制 `build/<ARCH>/` 到镜像对应 `basic/`。`basic/user/CMakeLists.txt` 将 `lib/*.c`、各架构 crt 和 clone 汇编链接到各 C 程序，使用 `-nostdlib`、`user.ld`、`-Ttext 0x1000`；生成源码目录 syscall_ids.h。`basic/user/build-oscomp.sh` 的默认 ARCH 是 riscv64。主镜像 `Makefile:5–62` 分别配置两架构的 musl/glibc 目录，创建无分区 EXT4 镜像；脚本对组标记追加 `-musl` 或 `-glibc`。镜像构建涉及其他组，不能据此认为整个镜像构建已在本机通过。
- CMake 中架构参数仅为 riscv32/riscv64 设置 `-march/-mabi`，LoongArch64 落入 `message("Unsupported arch")`，但没有 `FATAL_ERROR`；目录和源码存在不代表该路径已成功构建。主镜像的 `PREFIX` 指定 musl/glibc，但 basic CMake 自行设为 `${ARCH}-linux-gnu-`，因此不能假设两套 basic 二进制实际由各自 libc 工具链生成；需要复核。
- 基础组脚本 `scripts/basic/basic_testcode.sh:1` 以 BusyBox 输出组 START/END，进入 `basic/` 调用 `run-all.sh`；后者串行调用 32 个程序，程序输出 `========== START test_X ==========` 与 `========== END ... ==========`。`execve` 起始在旧程序、结束在 `test_echo` 的 main，两个标记名称不同；现有解析器只检查 END 字样。对于需要原样复现组执行，还须 shell、BusyBox、文件系统和进程启动功能；它们的完整 syscall 集合未静态穷尽。
- 官方测试源码内 `test_runner.py` 用日志路径读取全文、按换行分割，按标记收集输出，并调用各 `*_test.py`。`test_base.py` 将每次断言成功计 1，首次失败或异常终止当前测试；未匹配输出不是测试通过。协作仓库 `judge_basic.py` 从 stdin 读组输出，返回 `name/all/pass/score`，`score` 是通过断言数；两者输入和输出格式不同。
- **已发现协作评分器问题**：`judge_basic.py:131` 类名 `dup2_test`，runner 却按类名建键，而测例输出是 `test_dup2`，因此该项无法匹配到此类；另 `readlines()` 后 `data.append(line)` 未去除换行，`data[0] == "..."` 形式的精确比较会受到行尾 `\n` 影响。源码内 `test_runner.py` 使用 `split('\n')`，不具有完全相同的行为。也存在正则找不到时不执行某些断言的路径，因此 102 是声明项数，不能推断实际可达总分。需要核实当时真实评测器版本和预处理。
- 协作评分 README 规定按组标记截取中间内容并送 stdin；`testsuits-for-oskernel/README.md:30` 要求执行完后主动关机，QEMU 退出或达到最长时间后评分。该快照未给出可依赖的具体超时秒数；进程崩溃、未结束标记和不完整组输出在实际平台上的处理须确认。`run-all.sh` 未显式检查返回码并继续逐项执行，不等于评分器一定认定失败或成功。
- 本机已有四项测试是在 RISC-V64、FAT32、手动挑选程序与日志判分的本地流程；不包含完整 EXT4、musl/glibc 分组、BusyBox 执行与完整评测机流程。

### ABI 与封装

`lib/arch/riscv/syscall_arch.h` 使用 `ecall`，a7 为号、a0–a5 为参数、a0 为返回值；LoongArch64 对应文件使用 `syscall 0`、$a7 和 $a0–$a5。`lib/syscall.h` 返回原始值，不统一转换为 libc `errno`；本库有些测试只检查 `== -1`，不能假定所有负错误都等于 -1。`fork` → `clone`，`wait/waitpid` → `wait4`，`open` → `openat`，`dup2` → `dup3`，`pipe` → `pipe2`，`mkdir` → `mkdirat`，`unlink` → `unlinkat`，`get_time` → `gettimeofday`；具体封装在 `lib/syscall.c`。两个架构的 clone 汇编参数次序不同：RISC-V a3 为 tls、a4 为 ctid，LoongArch a3 为 ctid、a4 为 tls；该 ABI 仍需与目标内核核对。

LoongArch64 的 syscall 号码按本地 `lib/arch/loongarch64/syscall_ids.h.in` 逐项解析，含 `__NR3264_` 别名，不从 RISC-V 表推导。尤其 RISC-V 头定义 `__NR_fstat=80`，LoongArch 头未定义 `__NR_fstat`，`lib/syscall.c:131–168` 则条件选择 `statx=291` 并转换结构；需要干净构建验证头文件生成和实际预处理。源码存在 LoongArch ABI 不代表团队内核已支持 LoongArch。

## 逐项需求矩阵

源码列均相对于 `references/testsuits-for-oskernel/basic/user/src/oscomp/`，后跟关键测试函数行号；评分脚本为同目录 `<测例名>_test.py`（`mkdir_` 对应 `mkdir_test.py`）。直接列为测试体显式调用折算的 syscall；间接列含 `get_time` 的封装及每个程序的公共输出和退出，不重复包含 ELF 装载、shell 等范围外需求。`fstat@rv/statx@la` 为互斥架构条件分支。

| 顺序 / 测例 | 源码 | 目标及执行流程 | 直接 syscall | 间接 syscall | 底层依赖 | 条件、判定项及计分依据 | 已有测试证据 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 `brk` | `brk.c:15` | 查询并两次增加堆界各 64 字节；brk(0) 查询原值 | `brk` | `exit`, `write` | 可增长堆、页映射 | 三行堆地址；后两次分别较前一次 +64；3项；见对应评分文件 | 2026-12-03 RISC-V64 官方单项日志通过；2026-12-14 原始评分 3/3 |
| 2 `chdir` | `chdir.c:6` | 创建 test_chdir，chdir 返回 0，再读取工作目录 | `mkdirat`, `chdir`, `getcwd` | `exit`, `write` | 目录创建、当前工作目录 | 两行：chdir ret 为 0，路径含 test_chdir；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 3 `clone` | `clone.c:13` | 用自给栈创建子执行 child_func，父 wait 回收 | `clone`, `wait4`, `exit` | `exit`, `write` | 子上下文、调度、等待 | 至少三行，含子消息、pid 数字和 clone 成功；4项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |
| 4 `close` | `close.c:13` | 创建并写 test_close.txt，关闭返回 0 | `openat`, `write`, `close` | `exit`, `write` | 文件创建、FD 生命周期 | 至少一行，匹配 close 数字 success；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 5 `dup2` | `dup2.c:10` | 将 stdout 复制到 FD 100 并向其输出 | `dup3`, `write` | `exit`, `write` | FD 复制与共享输出 | 首行严格为两个空格加 from fd 100；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 6 `dup` | `dup.c:10` | 复制 stdout，要求新 FD 非负 | `dup` | `exit`, `write` | FD 分配 | 首行匹配 new fd is 数字，且新 FD 不为 1；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 7 `execve` | `execve.c:11` | execve test_echo，argv 含文件名；成功由新程序输出并结束 | `execve` | `exit`, `write` | ELF 加载、argv、进程替换；test_echo 文件 | 两行 I am test_echo. 和 execve success.；3项；见对应评分文件 | 未找到本项官方测试通过证据 |
| 8 `exit` | `exit.c:11` | fork 后子 exit(0)，父 wait 并检查返回子 PID | `clone`, `exit`, `wait4` | `exit`, `write` | 子退出、回收 | 首行 exit OK.；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 9 `fork` | `fork.c:13` | fork 后子输出并 exit(0)，父 wait 后输出状态 | `clone`, `exit`, `wait4` | `exit`, `write` | 地址空间复制、父子调度等待 | 至少两行，匹配父状态和子消息；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 10 `fstat` | `fstat.c:10` | 打开 ./text.txt，调用 fstat 并打印元数据 | `openat`, `fstat@rv/statx@la` | `exit`, `write` | 文件存在、stat ABI、元数据 | 返回 0，匹配 stat 输出且 nlink=1；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 11 `getcwd` | `getcwd.c:12` | 向 128 字节缓冲区读取当前目录，结果非空 | `getcwd` | `exit`, `write` | 当前工作目录、写回用户内存 | 匹配 getcwd: 路径 successfully!；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 12 `getdents` | `getdents.c:6` | 打开当前目录，读取 512 字节目录项并输出首项名称，然后关闭 | `openat`, `getdents64`, `close` | `exit`, `write` | 目录 FD、dirent64 布局 | 至少四行，FD>1、返回长度>1、成功消息、名称非空；5项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 5/5 |
| 13 `getpid` | `getpid.c:9` | 获取非负进程 ID 并打印 | `getpid` | `exit`, `write` | 进程标识 | 成功消息且 pid>0；3项；见对应评分文件 | 2026-12-03 RISC-V64 官方单项日志通过；2026-12-14 原始评分 3/3 |
| 14 `getppid` | `getppid.c:12` | 获取父进程 ID，正值打印成功 | `getppid` | `exit`, `write` | 父子关系 | 含 getppid success. ppid :；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 15 `gettimeofday` | `gettimeofday.c:13` | get_time 两次取时间，中间忙循环，检查正值和间隔 | — | `exit`, `gettimeofday`, `write` | 时钟与 timeval | 成功消息、至少三行及正间隔；3项；见对应评分文件 | 2026-12-03 RISC-V64 官方单项日志通过；2026-12-14 原始评分 3/3 |
| 16 `mkdir_` | `mkdir_.c:5` | 创建 test_mkdir，再以目录模式打开并关闭 | `mkdirat`, `openat`, `close` | `exit`, `write` | 目录创建及 O_DIRECTORY | 包含 mkdir ret: 和 mkdir success；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 17 `mmap` | `mmap.c:13` | 创建并写文件、fstat 获取大小、共享文件映射并读取，最后解除映射关闭 | `openat`, `write`, `fstat@rv/statx@la`, `mmap`, `munmap`, `close` | `exit`, `write` | 文件映射、内存访问、FD 和 stat | 长度至少 27，内容与指定字符串一致；3项；见对应评分文件 | 未找到本项官方测试通过证据 |
| 18 `mount` | `mount.c:12` | 默认 /dev/vda2 挂载 vfat 到 ./mnt，成功后卸载；可用 argv 覆盖 | `mount`, `umount2` | `exit`, `write` | 设备节点、vfat、挂载表 | 设备消息、mount return 0、成功消息、umount return 0；5项；见对应评分文件 | 未找到本项官方测试通过证据 |
| 19 `munmap` | `munmap.c:13` | 建立同 mmap 的文件映射后 munmap 并检查 0 | `openat`, `write`, `fstat@rv/statx@la`, `mmap`, `munmap`, `close` | `exit`, `write` | 映射和解除映射 | 长度至少 27、munmap return 0 和成功消息；4项；见对应评分文件 | 未找到本项官方测试通过证据 |
| 20 `openat` | `openat.c:5` | 打开 ./mnt 目录，再相对该 FD 创建 test_openat.txt 并关闭 | `openat`, `close` | `exit`, `write` | 目录相对路径与 FD 分配 | 目录 FD>1，新 FD 大于目录 FD，成功消息；4项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |
| 21 `open` | `open.c:5` | 打开 text.txt，read 至缓冲后写 stdout 并关闭 | `openat`, `read`, `write`, `close` | `exit`, `write` | 文件读取和输出 | 文件两行 Hi, this is a text file. / syscalls testing success!；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 22 `pipe` | `pipe.c:11` | pipe 后 fork，子写并关闭，父读到 EOF、输出并 wait | `pipe2`, `clone`, `close`, `read`, `write`, `wait4`, `exit` | `exit`, `write` | 管道共享、EOF、FD 引用、进程同步 | 前三行含 cpid 0、正 cpid 和管道成功文本；4项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |
| 23 `read` | `read.c:5` | 打开 text.txt 并读出、写 stdout、关闭 | `openat`, `read`, `write`, `close` | `exit`, `write` | 文件与标准输出 | 文件两行文本完整；3项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 3/3 |
| 24 `sleep` | `sleep.c:11` | 两次 get_time 间 sleep(1)，要求 sleep 返回 0 和经过至少 1 | `nanosleep` | `exit`, `gettimeofday`, `write` | 计时器、睡眠和调度 | 首行 sleep success.；2项；源码时间单位为毫秒，>=1 不等于精确验证一秒；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 25 `times` | `times.c:15` | 读取 tms，返回非负并打印四项 | `times` | `exit`, `write` | CPU 时间统计、结构体 | 成功消息及四个字段均非负；6项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 6/6 |
| 26 `umount` | `umount.c:12` | 先挂载 /dev/vda2 的 vfat 至 ./mnt，再卸载 | `mount`, `umount2` | `exit`, `write` | 挂载设备、文件系统和卸载 | 设备消息、mount return 0、umount success、return 0；5项；见对应评分文件 | 未找到本项官方测试通过证据 |
| 27 `uname` | `uname.c:17` | 填充 utsname 并打印六字段，返回非负 | `uname` | `exit`, `write` | 系统信息结构体 | 包含 Uname:；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 28 `unlink` | `unlink.c:14` | 创建并关闭 test_unlink，unlink 后再次打开应失败 | `openat`, `close`, `unlinkat` | `exit`, `write` | 路径、创建、删除语义 | 首行为两个空格加 unlink success!；2项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 2/2 |
| 29 `wait` | `wait.c:5` | fork 子输出并 exit(0)，父 wait 获得子 PID 和状态 | `clone`, `exit`, `wait4` | `exit`, `write` | 子回收和状态 | 按序 child / wait success / wstatus: 0；4项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |
| 30 `waitpid` | `waitpid.c:6` | fork 子 yield、输出并 exit(3)，父 waitpid 特定 PID | `clone`, `sched_yield`, `exit`, `wait4` | `exit`, `write` | 等待指定 PID、退出状态编码 | 按序 child / waitpid successfully / wstatus: 3；4项；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |
| 31 `write` | `write.c:6` | 向 stdout 写指定字符串，返回值须等于长度 | `write` | `exit`, `write` | 标准输出 | 首行 Hello operating system contest.；2项；见对应评分文件 | 2026-12-03 RISC-V64 官方单项日志通过；2026-12-14 原始评分 2/2 |
| 32 `yield` | `yield.c:8` | fork 三个子进程，各 yield 并输出五次，父 wait 三次 | `clone`, `sched_yield`, `getpid`, `exit`, `wait4` | `exit`, `write` | 并发调度、PID、等待 | 恰好 15 行，合并字符中 0、1、2 各至少出现三次；4项；并不严格验证交替；见对应评分文件 | 2026-12-03 审查时未找到通过证据；2026-12-14 原始评分 4/4 |

## 系统调用需求汇总

编号来自各架构 `syscall_ids.h.in`，表中引用为对应头文件行号；`—` 表示本测试库该路径未使用该架构调用，并非声称该架构完全不存在该号。关联测例列包含公共运行时依赖；“全部”即上面列表的 32 个。语义应结合上表各具体测例，不将不执行的替代分支计作当前架构需求。内核当前实现状态另见 TASK-01。

| syscall | RV64 编号 / 行号 | LA64 编号 / 行号 | 关联测例 | 类型 | 本组具体需求 | 封装依据 |
| --- | --- | --- | --- | --- | --- | --- |
| `brk` | 214 / 217 | 214 / 212 | `brk` | 直接 | 查询与增长 64 字节 | `lib/syscall.c:198` |
| `chdir` | 49 / 51 | 49 / 51 | `chdir` | 直接 | 进入相对目录 | `lib/syscall.c:208` |
| `clone` | 220 / 223 | 220 / 218 | `clone`, `exit`, `fork`, `pipe`, `wait`, `waitpid`, `yield` | 直接 | fork 和 clone 创建子任务并返回 PID | `lib/syscall.c:48` |
| `close` | 57 / 59 | 57 / 59 | `close`, `getdents`, `mkdir_`, `mmap`, `munmap`, `openat`, `open`, `pipe`, `read`, `unlink` | 直接 | 关闭普通文件、目录及管道端 | `lib/syscall.c:18` |
| `dup` | 23 / 26 | 23 / 26 | `dup` | 直接 | 复制 stdout，返回不同 FD | `lib/syscall.c:229` |
| `dup3` | 24 / 27 | 24 / 27 | `dup2` | 直接 | dup2 封装指定 100 且 flags=0 | `lib/syscall.c:234` |
| `execve` | 221 / 224 | 221 / 219 | `execve` | 直接 | 装载 test_echo，传 argv | `lib/syscall.c:71` |
| `exit` | 93 / 95 | 93 / 93 | 全部 32 项 | 公共运行时, 直接 | 退出并供等待者回收 | `lib/syscall.c:61` |
| `fstat` | 80 / 82 | — | `fstat`, `mmap`, `munmap` | 直接（RV条件） | 读取文件元数据及长度，RV 条件分支 | `lib/syscall.c:133` |
| `getcwd` | 17 / 20 | 17 / 20 | `chdir`, `getcwd` | 直接 | 向用户缓冲写当前路径 | `lib/syscall.c:203` |
| `getdents64` | 61 / 63 | 61 / 63 | `getdents` | 直接 | 按目录项 ABI 写入目录项 | `lib/syscall.c:219` |
| `getpid` | 172 / 175 | 172 / 170 | `getpid`, `yield` | 直接 | 返回正 PID | `lib/syscall.c:33` |
| `getppid` | 173 / 176 | 173 / 171 | `getppid` | 直接 | 返回正父 PID | `lib/syscall.c:38` |
| `gettimeofday` | 169 / 172 | 169 / 167 | `gettimeofday`, `sleep` | 间接调用 | 读时间并返回两个时间点 | `lib/syscall.c:100` |
| `mkdirat` | 34 / 37 | 34 / 37 | `chdir`, `mkdir_` | 直接 | 创建相对目录 | `lib/syscall.c:213` |
| `mmap` | 222 / 225 | 222 / 317 | `mmap`, `munmap` | 直接 | 文件共享映射并读取内容 | `lib/syscall.c:118` |
| `mount` | 40 / 42 | 40 / 42 | `mount`, `umount` | 直接 | 挂载 vfat 设备到 ./mnt | `lib/syscall.c:239` |
| `munmap` | 215 / 218 | 215 / 213 | `mmap`, `munmap` | 直接 | 解除映射返回 0 | `lib/syscall.c:123` |
| `nanosleep` | 101 / 103 | 101 / 101 | `sleep` | 直接 | sleep 封装请求 1 秒 | `lib/syscall.c:106` |
| `openat` | 56 / 58 | 56 / 58 | `close`, `fstat`, `getdents`, `mkdir_`, `mmap`, `munmap`, `openat`, `open`, `read`, `unlink` | 直接 | 打开文件/目录及按目录 FD 创建 | `lib/syscall.c:8` |
| `pipe2` | 59 / 61 | 59 / 61 | `pipe` | 直接 | flags=0 创建双端管道 | `lib/syscall.c:224` |
| `read` | 63 / 65 | 63 / 65 | `open`, `pipe`, `read` | 直接 | 文件及管道读取，EOF | `lib/syscall.c:23` |
| `sched_yield` | 124 / 126 | 124 / 124 | `waitpid`, `yield` | 直接 | 主动让出 CPU | `lib/syscall.c:43` |
| `statx` | — | 291 / 274 | `fstat`, `mmap`, `munmap` | 直接（LA条件） | AT_EMPTY_PATH 查询并转换 stat，LA 条件分支 | `lib/syscall.c:145` |
| `times` | 153 / 155 | 153 / 153 | `times` | 直接 | 填写四个非负 CPU 时间字段 | `lib/syscall.c:81` |
| `umount2` | 39 / 41 | 39 / 41 | `mount`, `umount` | 直接 | 卸载 ./mnt，flags=0 | `lib/syscall.c:244` |
| `uname` | 160 / 163 | 160 / 160 | `uname` | 直接 | 填写结构并输出 | `lib/syscall.c:193` |
| `unlinkat` | 35 / 38 | 35 / 38 | `unlink` | 直接 | 删除文件使后续 open 失败 | `lib/syscall.c:178` |
| `wait4` | 260 / 248 | 260 / 243 | `clone`, `exit`, `fork`, `pipe`, `wait`, `waitpid`, `yield` | 直接 | 等待任意/指定子进程并写状态 | `lib/syscall.c:66` |
| `write` | 64 / 66 | 64 / 66 | 全部 32 项 | 公共运行时, 直接 | 向 stdout、普通文件、管道写入 | `lib/syscall.c:28` |

## 已有证据与待确认问题

- `build/starry-brk-impl/final/official/judge.log` 与 `serial-plain.log`：write 2/2、getpid 3/3、gettimeofday 3/3、brk 3/3。2026-12-03 静态审查时仅这四项有当轮可核实的官方单测通过记录；其余当时不能由源码推断通过，后续实际结果见上表的 2026-12-14 补充。日志属于被忽略的本地产物。
- CMake 的 LoongArch 编译配置、`statx` 分支、clone 参数次序、两架构实际运行范围以及 musl/glibc 镜像构建需干净环境验证。源码与评分器并非严格锁定的单一版本，且协作评分器的 dup2 和行尾处理问题需先核对平台版本。
- 静态无法完整确定 shell/BusyBox、动态装载、运行环境和错误分支隐含的 syscall；`printf`、启动及失败路径已单列，但程序装载和调度并不是 syscall 数量统计。需验证官方镜像的目录、权限、设备 `/dev/vda2`、`mnt`、测试残留和超时规则。
- `clone.c` 传 `stack` 加 `1024` 字节而定义的是 1024 个 `size_t`；当前源码自身如此，不应擅自推断为 1024 项栈容量。`execve` 需要 `test_echo` 文件与非空 argv；`open`、`read`、`fstat` 依赖 text.txt；评分器对错误和部分输出可能产生部分得分。
- TASK-03 对照范围应涵盖上表 30 个去重 syscall 的实际适配、已接入/未接入及条件分支，并逐项核对调用语义、依赖和已有测试证据；这不是开发优先级或团队分工。

## AI 辅助记录

2026-12-03：AI 辅助只读检索参考仓库的执行列表、评分规则、测试源码和用户库，整理统计及跨架构差异，生成本文件；未运行新测例。直接/间接分类、外部评分器部署方式和所有动态依赖仍需人工复核与后续测试。
