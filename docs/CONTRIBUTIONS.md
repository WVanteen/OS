# 团队增量贡献

比较对象为 Starry-next 本地实际基线 `4c6903790285a39e6f29933c63739f8185a18b8a`。团队仓库保留上游导入 `4dbcb44`；具体第三方授权仍待核实。

| 类别 / 任务 | 问题与团队修改 | 证据与边界 |
| --- | --- | --- |
| 内核功能 DEV-001 | brk 地址空间堆状态、增长与收缩、fork 复制和 exec 初始化；`acf7281` 涉及 axmm、mm、task 及分发 | 官方 brk 3/3、边界和 fork 专项；[exec 回归](development/BRK_EXEC_REGRESSION.md)仅覆盖所列路径 |
| 内核修复 FIX-001 | 未知/未分发调用由退出或 panic 改为 `-ENOSYS`，安全查询完整编号；`2ba5b66` | [专项记录](development/SYSCALL_DISPATCH_FIX.md)，RISC-V64 验证 |
| 内核修复 FIX-002 | exec 清理旧空间之前检查目标文件是否存在；`2ba5b66` | [专项记录](development/BRK_EXEC_REGRESSION.md)；并非所有加载失败均可回滚 |
| 测试与工程 | 新增 `tests/syscall-dispatch/` 和 `tests/brk-exec/`，开展源码/测例审查与本地回归 | [测试汇总](TEST_REPORT.md)；本机 build 脚本及镜像未随仓库提交 |

getppid、uname、getcwd、times、sleep 是现有实现，本轮第一批验证中直接通过，不作为团队新增实现。项目文档与许可证声明是工程记录，不改变上游代码的授权。

- FIX-003（未提交）：目录打开时依据目录权限保留搜索能力，修复相对目录 FD 的 openat；新增 `tests/file-ops/dirfd.c`。基线和回归见 [第二批记录](testing/BASIC_SECOND_BATCH.md)，原始判分受日志干扰，其余已有文件功能不作为新实现。

- FIX-004 / TEST-005（未提交）：复用现有构建日志等级并让 panic、用户缺页诊断不依赖普通日志；RISC-V64 本地原始串口直接评分通过，详见 [日志兼容记录](testing/LOG_OUTPUT_COMPAT.md)。其他普通错误日志在评测模式仍关闭。

- FIX-005 / TEST-006（未提交）：原子替换与稀疏 FD 表复制、dup3/pipe2 参数检查、管道短读及端点基础语义和三项差分测试；非完整 Linux 语义。见 [第三批](testing/BASIC_THIRD_BATCH.md)。

- FIX-006 / TASK-04D-2A（未提交）：修复 TASK-04D 等待路径引入的调度让出回归；[验证范围](testing/WAIT_YIELD_REGRESSION.md)限于两个官方单项及三项专项，完整 27 项未重新运行。
