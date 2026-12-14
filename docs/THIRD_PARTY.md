# 第三方来源和许可证汇总

团队有权授权的新增代码采用 GPL-3.0-or-later（[官方文本](../LICENSE)）。原第三方代码保留其许可和版权；导师同意团队许可不等于获得第三方再分发授权。详细的逐包版本、许可证表达式、文件位置和待核项以 [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) 为准，本页不复制清单。

| 项目 | 来源 / 固定版本 | 使用与修改 | 再分发及核实状态 |
| --- | --- | --- | --- |
| Starry-next | https://gitlab.eduxiji.net/Azure_stars/starry-next.git `4c6903790285a39e6f29933c63739f8185a18b8a`；相关 https://github.com/arceos-org/starry-next | 内核基础，团队已修改 | 源码纳入团队仓库；旧版顶层原始许可证和授权尚未明确，待上游核实 |
| ArceOS | https://github.com/arceos-org/arceos；作为上述基线内嵌，独立上游 commit 未确认 | 内核模块，axmm 已修改 | 随源码分发；内嵌 Cargo 声明 GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0，具体组件适用范围待核实 |
| vendor | 各包来源及版本见 [清单](../THIRD_PARTY_NOTICES.md) 和各 Cargo.toml | 离线依赖；逐包修改状态待核实 | 纳入源码树；多种许可证，42 个包目录按历史扫描未发现许可证/通知文件，需逐包核实 |
| 官方测试 | https://github.com/oscomp/testsuits-for-oskernel.git `pre-2025` / `8b58dd16d26d30f7c74d48d5832d870d3051b703` | 本地测试源码；本轮未修改 | references 被忽略，未随主仓库分发；许可和衍生产物分发需核实 |
| 测试协作 | https://github.com/oscomp/oskernel-testsuits-cooperation `44fa7ac65f292580c3974a8252f533c4484ebe6b` | 本地评分参考；未修改 | 未随主仓库分发；实际评测版本对应关系待核实 |
| 环境参考 | https://github.com/zhouzhouyi-hub/os-contest-image.git `7e6dc2a240d763993ca38ca9041d33a31a1b0fee` | 本地环境及压缩包参考 | 被忽略；工具链与 QEMU 包的来源、校验和再分发许可待核实 |

`linked_list` 包级 `GPL-2.0-or-later` 与部分源码 `GPL-2.0` SPDX 的具体逐文件含义、许可证文本及兼容性需核实；Unicode、LLVM exception、MPL 等依赖也需逐项核对。不能因为目录无 LICENSE 就推断无授权，也不能因声明许可就认定整体兼容。公开再分发的许可审查仍未完成。
