# 内核日志与测例输出兼容性

日期：2026-12-03；FIX-004 / TEST-005。开发人员、Git commit 待填写，人工审核待完成。测试固定源码 `8b58dd16d26d30f7c74d48d5832d870d3051b703`，RISC-V64、QEMU 10.0.2、FAT32；不能视为完整官方 EXT4 平台成绩。

## 原因及方案

`arceos/modules/axlog` 的 `error!/warn!/info!` 与用户 write 最终都使用内核控制台；普通诊断行可插入 `START` 和 `END` 中，参考 `test_runner.py` 会把它们当用户输出。`build/basic-second/post/qemu.log` 中 `fatfs::dir` 的目录诊断、mkdir 的 mode 提示、unlink 后 ENOENT 诊断即为实例；之前基线的 openat 真实失败也造成缺失 END，评分器会吞掉下一个 START。这些是不同问题，不通过改评分器或伪造输出解决。

ArceOS Make 已有 `LOG` 选项，`features.mk` 转为 `axstd/log-level-*`；`log-level-off` 在编译时移除所有普通日志。调试使用 `LOG=info`；评测使用 `LOG=off`。用户的 `sys_write` 经 POSIX stdio 直接调用 `axhal::console::write_bytes`，不依赖日志等级。

原 `axruntime` panic handler 使用 `error!`，直接 LOG=off 会丢掉 panic；因此 `arceos/modules/axruntime/src/lang_items.rs` 改为通过 `axlog::ax_println!` 直接输出 PanicInfo。`src/mm.rs` 的用户缺页致任务退出信息也改用直接打印。实际两文件代码 diff 分别为 +2/-1、+1/-1；这些是保留异常诊断所需的小幅代码调整，并非新增日志子系统。**其他 error/warn 日志在 LOG=off 下仍被关闭**，不能推断所有可能的严重事件均有独立诊断；遇到非 panic、非该缺页路径的问题应切换调试模式，后续可进一步审查错误分级。

## 使用方法

当前已验证命令保存在被忽略的 `build/log-compat/build-debug.sh`、`build-release.sh` 与 `run.sh`，编译入口是 Starry-next 的 ArceOS Make 流程。参数与第二批一致，调试选择 `LOG=info`，评测选择 `LOG=off`；应按需要设置 `A`、`ARCH=riscv64`、`PLATFORM=riscv64-qemu-virt`、`FEATURES=fp_simd`、`BLK=y NET=y BUS=mmio`、隔离的 TARGET_DIR/OUT_DIR、nightly 与 Cargo 配置。两个模式需分别构建：编译期特性不是只在运行时改环境变量即可切换。这些脚本依赖本机环境并不会随 Git 克隆，不能视作可移植部署方案。

调试可在原始控制台看到任务启动、退出和诊断；评测模式正常情况下只关闭普通日志，不改用户输出。panic 或严重用户缺页直接输出仍可能打断评分，这是实际失败的诊断，不应过滤或伪造通过。正常关机的 info 日志在评测模式也会关闭，应结合 QEMU 状态、完整测试输出及专项结果检查。

## 测试与证据

使用第二批相同 `build/basic-second/user/paired.img`，SHA-256 `a5e53fc89e6ca212067af3e6bdd8d6e39be05a76a08036c6e517ef68eb64cac4`，`snapshot=on`；使用固定版本官方测试和评分器、18 项加已有 brk 边界/fork/exec、ENOSYS、目录 FD 专项。保留完整未处理的 `build/log-compat/{release,debug}/qemu.raw`、构建及执行命令日志，未更改用户程序和评分器。

历史第二批所称“原始 41/53”实际评分输入是去除 ANSI 控制码但保留内核诊断的 `serial-plain.log`，不是逐字节 QEMU 原始文件：对当时 `build/basic-second/post/qemu.log` 直接运行评分器会报错，错误见 `build/log-compat/debug/previous-literal-judge.err`。去掉诊断后曾得 53/53，但不用于本次验收。

本次 `LOG=off` 将 `build/log-compat/release/qemu.raw` **直接**作为 `test_runner.py` 的文件参数，得到第一批 25/25、第二批 28/28、总计 53/53；`judge.json` 保存原始输出，未经 ANSI/日志过滤。各专项有 PASS 标记；评测模式关闭了常规任务退出日志，不能仅从该日志断言每个任务退出码，调试模式另一次同镜像运行记录所有任务退出 0、正常关机，两个 QEMU status 均为 0。

严重异常单独验证：用同镜像的独立 LOG=off 内核请求不存在的启动测试程序，触发真实 loader panic，`panic/qemu.raw` 保留 `panicked at ... NotFound`；这是故障注入，不是正常回归。用户缺页测试 `tests/logging/fault.c` 使用含该测试的新镜像副本，`fault/qemu.raw` 显示 `segmentation fault ... exit!`；不以 QEMU 退出 0 作为故障成功的唯一证据。主 18 项验收使用未修改的相同第二批镜像。两类故障注入并不覆盖所有严重异常。

精简摘要与原文件哈希见 [证据](evidence/2026-12-03-log-compat.md)；本机 `build/log-compat/` 被忽略，克隆后不可获得。AI 辅助源码审查、实现及实测、文档整理；人工审核待完成。未安装软件、修改评分脚本或更新参考仓库。
