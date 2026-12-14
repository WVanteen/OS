# 内核架构（当前实现与方向）

## 当前实现

项目基于 [Starry-next](https://gitlab.eduxiji.net/Azure_stars/starry-next.git) 的 `4c6903790285a39e6f29933c63739f8185a18b8a`，并包含 `src/starry-next/arceos/` 与 `vendor/`。`src/starry-next/src/` 的 main、loader、mm、task 和 syscall_imp 分别承担测试任务启动、ELF 装载、用户地址空间、任务与系统调用处理。来源和许可见 [第三方](THIRD_PARTY.md)。

RISC-V64 本地由 OpenSBI/QEMU 启动 ArceOS，加载内核与文件系统后由 main 顺序创建用户任务；用户态 `ecall` 由 `arceos/modules/axhal/src/arch/riscv/trap.S`、`trap.rs` 保存上下文，a7 为调用号、a0–a5 为参数，进入 `src/syscall_imp/mod.rs` 分发并将结果写回 a0。未支持号返回 `-ENOSYS`；细节见 [修复记录](development/SYSCALL_DISPATCH_FIX.md)。

任务实现位于 `src/task.rs`；当前 clone、wait 和 exec 仅支持部分语义。`src/mm.rs` 加载 ELF 和栈，`axmm` 维护映射、堆起点与 break；团队 brk 按需增减页面，fork 复制堆状态，exec 重装时初始化堆。缺失文件检查及仍未解决的其他失败回滚见 [exec 回归](development/BRK_EXEC_REGRESSION.md)。文件描述符、I/O 与目录系统调用经 `syscall_imp/fs` 和 `arceos_posix_api` 调用 ArceOS 文件系统；本地验证使用 FAT32 和 virtio 块设备，未验证完整官方 EXT4 路径。

## 后续方向

LoongArch64 目标仅为规划：需分别建立架构启动、trap、上下文、页表、系统调用 ABI、平台设备与验证，保留可复用的公共逻辑。不得把工具链或 QEMU 可用视作内核适配完成。当前 syscall 处理、用户指针、进程父子关系及文件操作的局限参见 [历史审查](audits/SYSCALL_AUDIT.md)。

第二批本地修复：目录句柄打开时按目录已有权限保留搜索能力，供相对目录 FD 的文件查找使用；具体实现和测试边界见 [第二批记录](testing/BASIC_SECOND_BATCH.md)。

日志运行方式补充：构建时 `LOG=info` 保留普通诊断，`LOG=off` 禁用普通日志；panic 与用户严重缺页经独立控制台打印，其他 error 日志仍可能被关闭。详见 [日志兼容记录](testing/LOG_OUTPUT_COMPAT.md)。

第三批：FD 表通过锁内替换并用 `Arc<FileLike>` 保留共享打开对象；管道为共享有界环形缓冲，暂用 yield 等待，未实现完整信号、非阻塞或等待队列。见 [第三批](testing/BASIC_THIRD_BATCH.md)。
