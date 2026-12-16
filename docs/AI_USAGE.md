# AI 辅助使用记录

本表依据现有对话和专项文档整理，不推断未保存的提示词、开发人员或人工审核结论。ChatGPT 在会话中用于任务规划、技术决策辅助和结果讨论；Codex 用于源码审查、实现、测试及文档整理。具体历史过程如缺少记录，标为不完整；所有结论均需人工复核。

| 日期 / 编号 | 辅助内容及关联 | 验证 / 人工审核 |
| --- | --- | --- |
| 历史日期不全 / DEV-001、TEST-001 | 环境和 brk 早期开发的 AI 使用细节未完整保存 | 有后续测试证据；人员及人工审核状态待确认 |
| 2026-12-03 / AUDIT-001、AUDIT-002 | Codex 静态检查调用和官方测例，见 [审查](audits/SYSCALL_AUDIT.md)、[测例](audits/BASIC_TEST_AUDIT.md) | 源码交叉核对；人工审核状态待确认 |
| 2026-12-03 / FIX-001 | Codex 分析、修改及前后测试；ChatGPT 任务和结果讨论 | [专项记录](development/SYSCALL_DISPATCH_FIX.md)；人工审核状态待确认 |
| 2026-12-03 / TEST-002、FIX-002 | Codex 设计 exec 堆测试、复现并做缺失文件最小修复 | [回归](development/BRK_EXEC_REGRESSION.md)；其他失败待验证，人工审核待确认 |
| 2026-12-03 / TEST-003 | Codex 执行基线与专项回归并整理评分 | [第一批](testing/BASIC_FIRST_BATCH.md)；人工审核待确认 |
| 2026-12-03 / DOC-001 | Codex 整理目录、核对引用、提取精简证据 | 本轮不运行新内核测试；人工审核待完成 |
| 2026-12-03 / TEST-004、FIX-003 | Codex 构建夹具、检查原始与去诊断日志、定位并修改目录 FD 搜索能力、执行回归 | [第二批记录](testing/BASIC_SECOND_BATCH.md)；人工审核待完成 |
| 2026-12-03 / FIX-004、TEST-005 | Codex 核对日志路径、保留 panic/缺页诊断、测试两种配置与原始串口直接评分 | [日志兼容记录](testing/LOG_OUTPUT_COMPAT.md)；人工审核待完成 |
| 2026-12-03 / FIX-005、TEST-006 | Codex 研究 Linux 手册、审查并修改 FD/管道、运行 Linux 差分和 QEMU 回归 | [第三批记录](testing/BASIC_THIRD_BATCH.md)；人工审核待完成 |
| 2026-12-14 / TEST-007、TASK-04A | Codex 依据现有工具链隔离构建、运行 21 项回归与六项进程测例，分析源码并记录摘要 | [阶段证据](testing/evidence/2026-12-14-task-04a.md)；人工审核待确认 |
| 2026-12-14 / DOC-002、TASK-04B | Codex 核对未提交修改、摘要和评分，整理文档及提交方案；本轮未重跑测试 | 对照构建产物和 Git 只读输出；人工审核待确认 |
| 2026-12-14 / TEST-008、TASK-04C | Codex 审查源码，设计隔离专项、构建运行并整理失败证据 | [报告](testing/PROCESS_BOUNDARY.md)；人工审核待确认 |
| 2026-12-15 / FIX-006、TASK-04D-2A | Codex 对照隔离证据实施单行修复、构建运行指定测例并整理日志 | [记录](testing/WAIT_YIELD_REGRESSION.md)；人工审核待确认 |
| 2026-12-15 / TEST-009、TASK-04D-2B | Codex 核对参数策略、编写子进程保护测试、运行回归并整理证据 | [记录](testing/PROCESS_ARGUMENTS.md)；人工审核待确认 |
| 2026-12-15 / AUDIT-003、TASK-04D-3 | Codex 审查分配器，在隔离副本使用固定大小诊断并运行对照与独立位图实验 | [记录](testing/MEMORY_ALLOCATION_DIAGNOSIS.md)；人工审核待确认 |
