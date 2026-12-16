# 文档导航

建议先阅读 [进度](PROGRESS.md)、[架构](ARCHITECTURE.md)、[测试汇总](TEST_REPORT.md)，再按任务查阅专项记录。[文档管理规范](DOCUMENTATION.md)规定维护方法。

| 文档 | 职责 |
| --- | --- |
| [开发环境](ENVIRONMENT.md) | 本机历史环境记录，注意其中早期状态标注 |
| [开发总记录](DEVELOPMENT.md) | 任务编号、成果、状态与提交关联 |
| [团队贡献](CONTRIBUTIONS.md) | 相对基线的功能、修复与工程贡献 |
| [第三方项目](THIRD_PARTY.md) | 来源、许可状态及完整清单入口 |
| [AI 使用](AI_USAGE.md) | 可核实的辅助范围和审核状态 |
| [系统调用审查](audits/SYSCALL_AUDIT.md) | 历史源码矩阵和风险 |
| [basic 审查](audits/BASIC_TEST_AUDIT.md) | 固定版本测例与评分需求 |
| [异常分发修复](development/SYSCALL_DISPATCH_FIX.md) | 原因、实现和专项验证 |
| [brk exec 回归](development/BRK_EXEC_REGRESSION.md) | 成功与失败路径验证及风险 |
| [第一批 basic](testing/BASIC_FIRST_BATCH.md) | 基线、命令、评分及专项回归 |
| [精简测试证据](testing/evidence/2026-12-03-basic-first.md) | 从本地日志整理的得分与关键输出 |

专项保留细节，核心文档仅汇总并链接；历史记录中当时的 HEAD 和状态不代表当前状态。原始日志位于被忽略的 `build/`，不随克隆提供。

第二批文件和目录的基线、修复及回归见 [第二批测试记录](testing/BASIC_SECOND_BATCH.md)，原始与去诊断评分摘要见 [精简证据](testing/evidence/2026-12-03-basic-second.md)。

两种日志配置、未经处理串口的判分与异常注入结果见 [日志兼容记录](testing/LOG_OUTPUT_COMPAT.md)。

第三批设计参考见 [Linux FD 与管道](research/LINUX_FD_PIPE.md)，测试和修改见 [第三批记录](testing/BASIC_THIRD_BATCH.md) 与 [精简证据](testing/evidence/2026-12-03-basic-third.md)。

2026-12-14 当前工作树的七次构建、27 项结果及文件摘要见 [TASK-04A 阶段测试证据](testing/evidence/2026-12-14-task-04a.md)。

进程管理边界专项结果及源码定位见 [TASK-04C 测试报告](testing/PROCESS_BOUNDARY.md)。

等待调度回归修复及两种日志模式下的测试结果见 [TASK-04D-2A 记录](testing/WAIT_YIELD_REGRESSION.md)。

非法进程管理参数及子进程保护测试见 [TASK-04D-2B 记录](testing/PROCESS_ARGUMENTS.md)。

内存碎片、页表及任务扩展生命周期的隔离分析见 [TASK-04D-3 诊断记录](testing/MEMORY_ALLOCATION_DIAGNOSIS.md)。
