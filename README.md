# OS Kernel 62

本项目面向全国大学生计算机系统能力大赛 OS Kernel 62 赛题，以 [Starry-next](https://github.com/arceos-org/starry-next) 为基础开展内核二次开发。目标架构为 RISC-V64 和 LoongArch64；LoongArch64 内核支持尚未完成，不能将工具链或 QEMU 可用视作内核支持完成。

## 开发环境与目录

已记录的开发环境为 WSL2 Ubuntu 22.04，并使用 Docker 辅助测试和环境复现；RISC-V64、LoongArch64 交叉工具链及 QEMU 的安装与初步验证见 [环境记录](docs/ENVIRONMENT.md)。该记录反映较早阶段，文中“尚未完成”的测试状态不代表下表的后续结果。Starry-next 的 Rust 工具链配置见 `src/starry-next/rust-toolchain.toml`。

- `src/starry-next/`：基线内核、ArceOS 和离线依赖 `vendor/`。
- `docs/`：开发环境记录。
- `toolchain-tests/`：工具链验证源码；编译产物不纳入版本管理。
- `build/`、`target/`：本机构建产物，已忽略。
- `references/`：本地测试与参考仓库，已忽略。
- `src/qemu-10.0.2-la-patchJuly142025/`：本地 QEMU 源码，已忽略。

文档导航与最新状态见 [docs/README.md](docs/README.md)。

## 已验证成果

2026-12-14，RISC-V64 本地 FAT32 验证了 27/32 个 basic 程序，对应 82/102 个声明判定项，已执行的 82/82 项全部通过。结果来自七次内核构建和运行，并非单个内核一次执行 27 项；第四批六项由已有实现通过，本轮未修改内核功能。该覆盖情况不是项目完成度或比赛成绩，完整记录见 [测试汇总](docs/TEST_REPORT.md)和 [阶段证据](docs/testing/evidence/2026-12-14-task-04a.md)。RISC-V64 当前有 33 项系统调用接入分发，不代表 Linux 语义完整。以下四项为早期验证结果。

| 测例 | 官方判分 |
| --- | --- |
| write | 2/2 |
| getpid | 3/3 |
| gettimeofday | 3/3 |
| brk | 3/3 |

`write`、`getpid`、`gettimeofday` 使用 Starry-next 原有功能进行验证；`brk` 为本团队在基线上的新增实现。具体基线、第三方来源及许可待核事项见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

## 许可证

团队有权授权的新增代码采用 GPL-3.0-or-later；[LICENSE](LICENSE) 为 GNU GPL 第 3 版官方原文。第三方代码继续受其各自适用的许可和版权声明约束；Starry-next 旧版顶层许可及部分依赖的授权与兼容性尚待核实，项目许可选择不代表已取得第三方重新分发授权。
