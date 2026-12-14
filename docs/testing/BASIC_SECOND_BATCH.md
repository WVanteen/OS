# 第二批文件与目录测试及修复

> 后续验证：采用评测构建配置后，QEMU 原始文件直接评分取得 53/53；本文保留此前基线和过滤结果，详见 [日志兼容记录](LOG_OUTPUT_COMPAT.md)。

日期：2026-12-03；任务 TEST-004 / FIX-003，开发人员待填写、Git commit 待填写。HEAD `2ba5b66`，保留此前文档管理工作区变更。测试源码 `pre-2025` / `8b58dd16d26d30f7c74d48d5832d870d3051b703`；协作评分器 `44fa7ac65f292580c3974a8252f533c4484ebe6b`。本机 RISC-V64、QEMU 10.0.2、FAT32；不是完整官方 EXT4 评测。

## 测例、依赖和输入

下列编号来自 `src/starry-next/vendor/syscalls/src/arch/riscv64.rs`，测试及评分源码见 `references/testsuits-for-oskernel/basic/user/src/oscomp/`，封装在 `basic/user/lib/syscall.c`。所有程序还依赖用户库输出 write 和退出 exit。

| 程序 | 主要系统调用 | 测试条件及评分要求 |
| --- | --- | --- |
| open | openat 56、read 63、write 64、close 57 | 库的 open 转 openat；读取官方 `text.txt` 的两行；3 项 |
| openat | openat 56、close 57 | 打开 `./mnt` 目录，从该目录 FD 创建文件；FD 递增及成功消息；4 项 |
| close | openat 56、write 64、close 57 | 新建写入后关闭成功；2 项 |
| read | openat 56、read 63、write 64、close 57 | 读取 `text.txt` 两行；3 项 |
| fstat | openat 56、fstat 80 | 读取文件属性，返回 0、格式及 nlink 1；3 项 |
| chdir | mkdirat 34、chdir 49、getcwd 17 | 建目录、进入并输出路径；3 项 |
| mkdir_ | mkdirat 34、openat 56、close 57 | 创建目录并以目录选项打开；3 项 |
| getdents | openat 56、getdents64 61、close 57 | 枚举 `.` 的目录项并输出名称；5 项 |
| unlink | openat 56、close 57、unlinkat 35 | 创建文件，删除后再次打开应失败；2 项 |

文件 FD 表在 `arceos/api/arceos_posix_api/src/imp/fd_ops.rs`，`sys_openat` 按绝对路径、AT_FDCWD 或目录 FD 分支解析，底层 `axfs/src/fops.rs` 对目录节点能力校验。cwd 保存在 axfs 命名空间资源；fstat 经 POSIX stat 转换到用户 Kstat；getdents 当前手工编码目录项，完整 ABI 未在本轮证明。

## 夹具和基线

原镜像 `build/basic-first/user/disk.img` 原样保留；复制后加入九个从官方源码新编译的程序、原样 `text.txt`，并建立官方构建流程所需 `mnt/test_mount`。本机 FAT 宿主工具建目录后 `fsck.fat -n` 报目录项问题；在新副本上运行 `fsck.fat -a` 修复两次后再以 `-n` 检查干净。`layout.log` 验证 `mnt/test_mount` 和根目录；额外加入 `dirfd` 专项得到 `paired.img`，SHA-256 `a5e53fc89e6ca212067af3e6bdd8d6e39be05a76a08036c6e517ef68eb64cac4`。基线与修复后均使用该同一镜像的 QEMU `snapshot=on` 写时复制，原文件摘要保持一致；没有修改官方测试源码或评分器。

基线：close 2/2、fstat 3/3、read 3/3。chdir、mkdir、getdents、unlink 的用户输出符合预期，但内核诊断日志进入测例数据使原始串口评分器分别只给 1/3、1/3、1/5、1/2。openat 返回 -1，用户程序断言退出 -100；其未输出 END 导致源码内 `test_runner.py` 吞掉随后 open 的 START，整段原始日志中 open 记 0/3。单独截取原始 open 块用同一评分器为 3/3，不是 open 失败。原始基线合计 13/28；保存 `baseline/judge.log`、`paired-baseline/judge-raw.log`、`paired-baseline/open-judge.log`。对去除内核诊断行的数据评分为 23/28，仍受未结束 openat 污染，不能简单解释成真实功能得分。

## 修改及专项

`axfs/src/fops.rs` 的 `Directory::_open_dir_at` 原本仅把打开 flags 转成能力；普通只读目录 FD 没有 EXECUTE，而 `access_at` 要求 EXECUTE 才能相对查找，因此 openat 失败。修复为在检查原请求权限后，仅当目录现有权限允许搜索时赋予该目录句柄 EXECUTE 能力；不根据测试程序名或路径特殊处理。相对 HEAD 此文件新增 9 行、删除 2 行。FAT 模式权限、路径和用户指针的完整 Linux 语义仍需后续验证。

新增 `tests/file-ops/dirfd.c`：打开绝对目录、相对读取既有空文件和 EOF、重复关闭/无效 FD 拒绝、绝对路径忽略无效 dirfd、相对创建写入并重新打开读取，以及关闭目录后拒绝相对打开。`post/serial-plain.log` 记录 `DIRFD PASS`、任务退出 0。该测试不证明所有权限、竞态或边界路径。

## 修复后联合回归

原始串口直接交给固定 `test_runner.py`：第一批 25/25、第二批 16/28，共 41/53；内核 info/error 日志仍插入测例行，不应误称原始输出 28/28。单独保存的 `serial-user.log` 按时间戳格式去除内核诊断行后，使用相同评分器得到第二批 28/28、第一批 25/25，即选择性本地回归 18 个程序、53/53；处理后的结果不代表未经处理的官方评分，也不代表比赛得分。对照：基线 openat 的用户断言是真实失败，其余多个低分是日志混入及评分器对缺失 END 的解析限制。

同次 post 运行 brk 边界和 fork、brk exec 成功与缺失文件失败、ENOSYS 三组及 dirfd 专项均 PASS；所有测试任务退出 0、QEMU status 0、日志显示关机。原始日志、执行命令、评分输出和校验分别保留在 `build/basic-second/`（被忽略）：`build-user.sh`、`build-kernel.sh`、`build-post.sh`、`run-paired-baseline.sh`、`run-post.sh`、`paired-baseline/`、`post/`、`image*.log` 和 `layout.log`。处理脚本 `build/basic-second/score.py` 去除 ANSI 及时间戳格式的内核诊断行，原始日志不被覆盖；详情及摘要见 [精简证据](evidence/2026-12-03-basic-second.md)。

## 未解决事项与 AI 记录

日志干扰、原始评分器的缺失 END 行为、getdents 目录位置与布局、fstat 固定属性、错误码、用户指针有效性、FAT 权限以及目录模式均有局限；缺少全面边界与并发验证。exec 除缺失文件外仍非事务式，LoongArch64 和 EXT4 未验证。AI 辅助阅读源码、构建夹具、复现、实施修复和测试及整理文档；人工审核待完成。未安装工具、更新参考仓库或更改官方测试。
