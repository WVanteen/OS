# 系统调用异常分发修复记录

> 后续进展：brk 的 exec 成功及不存在文件失败路径已进行专项回归；其他 exec 失败路径仍未完成回滚，见 [BRK_EXEC_REGRESSION.md](BRK_EXEC_REGRESSION.md)。下文为当时的历史记录。

日期：2026-12-03。基于团队 HEAD `2ccc28a`，保留 TASK-01 和 TASK-02 的审查文档。本次仅修复异常编号分发，不添加新的系统调用，也不进行 LoongArch64 适配。

## 原因与修改

RISC-V 用户 `ecall` 的编号由 `arceos/modules/axhal/src/arch/riscv/trap.rs` 从 a7 读取，分发结果写回 a0。修改前 `src/syscall_imp/mod.rs` 使用 `Sysno::from(syscall_num as u32)`：未知编号在 `vendor/syscalls/src/arch/macros.rs` 的转换中 panic；表中已定义但未接入的调用则执行 `axtask::exit(ENOSYS)`，退出当前任务。转换还会截断 64 位编号，可能把大编号误识别为有效调用。

`handle_syscall` 现用 `Sysno::new(syscall_num)` 安全查表，不截断编号。查表失败和未接入分支均以现有 `LinuxError::ENOSYS.code()` 返回负错误号；查表失败的提前返回也执行从内核到用户的时间统计。现有 syscall 分支和 RISC-V ABI 写回逻辑未改。

## 测试方法与证据

专项源码 `tests/syscall-dispatch/enosys.c` 以 RISC-V `ecall` 直接发送编号，并检查返回值 `-38`；每次错误后执行 `getpid`、输出成功标记，程序返回 0。以 `TEST_CASE=1/2/3` 分别编译为 `case1`、`case2`、`case3`，使用现有官方测试用户库、RISC-V 裸机 GCC、FAT32 工具、隔离 nightly 和 ArceOS Make 构建流程。

- 修改前：`build/syscall-dispatch/pre/qemu2.log` 中，已定义但未分发的 174（getuid）使 case1 以 38 退出；随后 9999 触发 `invalid syscall` panic，两个程序都未完成错误后的继续执行。首次 `pre/qemu.log` 因镜像内程序名查找失败而没有触发专项调用；该次失败不能作为分发缺陷证据。
- 修改后：`build/syscall-dispatch/post/qemu.log` 中 174、9999、`0xffffffff`、`0x1000000ac`（低 32 位为 getpid 编号 172）及 `~0UL` 全部返回 `-38`，每次之后 getpid 和输出成功，三个用户任务均以 0 退出。未出现 panic，日志记录关机，`qemu.status` 为 0。
- 同次运行已有的官方用户 ELF：`brk` 3/3、`write` 2/2、`getpid` 3/3、`gettimeofday` 3/3；固定参考仓库 `basic/user/src/oscomp/test_runner.py` 对去除 ANSI 色彩的串口日志打分，结果保存在 `build/syscall-dispatch/post/judge.log`。共 11/11。该流程使用 FAT32，复用了此前已构建的官方 ELF 与镜像副本，不代表完整 EXT4 官方评测。
- 前后构建分别使用隔离的 `pre/target`、`post/target` 和各自输出目录；日志和镜像均保留在被 Git 忽略的 `build/syscall-dispatch/`，不会自动随仓库提交。专项源码随项目保留，但独立复现仍依赖当前本机已有的用户库、工具链和 FAT 工具。

## 改动统计与贡献

相对 HEAD 的内核代码 diff：`src/starry-next/src/syscall_imp/mod.rs` 新增 7 行、删除 2 行；新增专项用户测试 `tests/syscall-dispatch/enosys.c` 44 行。上述统计不包含文档，新增文件按实际行数计。功能增量为未知和未分发 syscall 的可恢复错误处理及超出 u32 范围的安全查表；不改变现有 brk 实现。

AI 辅助完成源码定位、前后对照测试、最小代码修改、评分日志核对和本文档；仍需人工审核。尚未验证其他目标架构、完整 basic 套件、用户态对所有错误的 libc 封装行为，brk 的 exec 生命周期独立回归仍未完成。
