# OS Kernel 62 开发环境

## 1. 开发方案

- 日常开发：WSL2 Ubuntu 22.04
- 测试与环境复现：Docker
- 目标架构：RISC-V64、LoongArch64
- 环境管理：保持原有 WSL/ROS2 配置，仅隔离存在冲突风险的依赖
- 不修改系统 Python、GCC、LLVM 和原有 Shell 配置

## 2. 已安装工具

| 工具 | 版本 |
|---|---|
| WSL | 2.6.3.0 |
| Ubuntu | 22.04.5 LTS |
| Docker Engine | 29.9.1 |
| Git | 2.34.1 |
| GCC / G++ | 11.4.0 |
| Make | 4.3 |
| Python | 3.10.12 |
| Rust | 1.100.0 |
| LLVM / Clang / LLD | 14.0.0 |
| RISC-V64 GCC | 10.2.0 |
| LoongArch64 GCC | 13.2.0 |
| Meson | 1.12.1 |
| QEMU | 10.0.2 |

## 3. Rust 编译目标

- riscv64gc-unknown-none-elf
- riscv64imac-unknown-none-elf
- loongarch64-unknown-none

## 4. 工具链目录

LoongArch64 GCC：

/opt/oskernel-toolchains/gcc-13.2.0-loongarch64-linux-gnu/

QEMU：

/opt/oskernel-toolchains/qemu-10.0.2-la-patchJuly142025/

Meson Python 虚拟环境：

~/.venvs/qemu-build/

## 5. 参考环境来源

仓库：
https://github.com/zhouzhouyi-hub/os-contest-image

Commit：
7e6dc2a240d763993ca38ca9041d33a31a1b0fee

## 6. 已完成验证

- WSL2 Ubuntu 正常运行
- Docker Desktop 与 WSL 集成正常
- Rust 双架构编译目标已安装
- RISC-V64 GCC 成功生成 ELF64 目标文件
- LoongArch64 GCC 成功生成 ELF64 目标文件
- QEMU RISC-V64 10.0.2 正常运行
- QEMU LoongArch64 10.0.2 正常运行
- 两个 QEMU 均支持 virt 机器

## 7. 尚未完成

- 官方测例获取与分析
- 官方 EXT4 测试镜像配置
- Docker 评测环境复现
- 双架构完整内核编译
- 双架构内核启动测试
- 官方 basic 测例测试

## 8. 注意事项

本文件记录的是当前 WSL 本地开发环境，
不代表已经验证与最终竞赛评测环境完全一致。

后续应记录：
- 基础内核的固定 Commit
- 实际构建命令
- 官方测试镜像来源与版本
- 测例运行结果
- Docker 镜像版本与复现方法
