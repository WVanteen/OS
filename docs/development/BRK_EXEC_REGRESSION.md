# brk 的 exec 生命周期回归

日期：2026-12-03。基于本轮开始时的未提交 ENOSYS 修复；不修改官方测试或工具链。本轮新增 `tests/brk-exec/parent.c`、`child.c`，并针对复现的不存在文件失败路径在 `src/starry-next/src/task.rs` 增加两行检查。

## 实现与风险

`src/mm.rs:29` 的 `map_elf_sections` 将各 ELF LOAD 段末尾按页对齐后的最大值用作 `heap_start`，映射用户栈后调用 `init_heap`。`arceos/modules/axmm/src/aspace.rs` 在 `AddrSpace` 中保存 `heap_start` 和 `program_break`；`set_program_break` 完成页分配、收缩和状态更新。fork 的 `clone_or_err` 复制堆状态与地址空间；exec 的 `src/task.rs:302` 先检查是否共享，再调用 `unmap_user_areas` 清除旧用户映射及堆状态，接着映射新的 ELF 并重新 `init_heap`。

修复前，如果可执行文件不存在，exec 先销毁旧地址空间，随后 `src/loader.rs:105` 的读取 `unwrap()` 引发 panic。现于销毁前查询文件 metadata；不存在时返回错误，调用方可继续使用旧堆。此改动**只解决已复现的缺失文件路径**：文件存在但不可读取、格式错误、加载或分配失败、检查与读取之间文件变化等情形仍可能在销毁旧空间后失败或 panic；没有实现通用的事务式 exec 回滚，也不能声称所有 execve 失败都保留原地址空间。现有 argv/envp、多级路径等 exec 限制不在本轮修复范围。

## 专项设计和结果

`parent.c` 以 brk 查询起点、增长 4 MiB 并以 `0xa5` 填满；成功路径 exec 到 `exnew`，失败路径 exec 不存在的 `no_such`。`child.c` 比较新 break 与按目标 ELF LOAD 段计算的页对齐末尾，增长 4097 字节，逐字节检查零初始化，写入后缩小、重增长并再次检查清零。目标以 `expected_heap=0x2000` 链接：`build/brk-exec/user/exnew-elf.log` 显示唯一 LOAD 段虚拟地址 0x1000、memsz 0xfe1，末尾向上对齐为 0x2000；若重编目标导致布局变化，必须重新计算预期值。

修改前 `build/brk-exec/pre/qemu.log` 记录旧堆 `[0x2000,0x402000)` 已写满，新程序的 break 为 0x2000，`EXEC HEAP PASS`，随后不存在文件测试引发 loader panic。新旧虚拟地址相同不是判据：旧 break 为 0x402000，新 break 是由新 ELF 独立计算的 0x2000，且新堆区域落在此前写满非零字节的旧堆范围内，4097 字节检查为零。

修改后 `build/brk-exec/post/qemu.log` 中成功路径 `EXEC HEAP PASS`；失败路径 `EXEC FAILURE PRESERVATION PASS`，检查 exec 返回负值、旧 break、堆首尾标记，并再次增长和缩小。两个用户任务均以 0 退出。以上仅验证缺失文件失败，以及本次 ELF 和单进程布局；没有验证所有执行失败的原子性。

## 回归

同一 RISC-V64 QEMU / FAT32 镜像运行记录 `build/brk-exec/post/qemu.log` 与 `qemu.status`：

- `BRK BOUNDARY PASS`：增长、收缩、非法/超范围请求、内存不足回滚及重新增长清零。
- `FORK HEAP PASS`：fork 后父子堆数据和 break 的特定隔离路径。
- `case1`、`case2`、`case3`：ENOSYS 的已定义未分发、未定义和超大编号测试全部通过，错误后可继续执行。
- 官方 basic：`write` 2/2、`getpid` 3/3、`gettimeofday` 3/3、`brk` 3/3，合计 11/11，依据 `build/brk-exec/post/judge.log`；测试程序及镜像复用现有构建产物。
- 所有测试任务返回 0，日志含关机信息，QEMU 状态为 0；没有把 QEMU 退出码单独当成通过依据。完整官方 EXT4 评测及其他架构未运行。

旧测试二进制取自 `build/starry-brk-impl/final/{boundary,fork}/boundary` 和 `build/syscall-dispatch/user/case{1,2,3}`；镜像由原官方测试镜像复制后加入专项程序，`image-post.log` 记录写入读回和 FAT 检查。构建、镜像和运行日志位于被忽略的 `build/brk-exec/`，不会随 Git 克隆提供。

## AI 辅助记录

AI 辅助审查代码、编写专项用户程序、复现失败、实施缺失文件的最小检查并运行回归；测试记录和残留风险需人工审核。尚需针对 exec 的其它失败路径设计事务式地址空间替换及验证，不能将本轮单一失败案例推广为全部错误均可回滚。
