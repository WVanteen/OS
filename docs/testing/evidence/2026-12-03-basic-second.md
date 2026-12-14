# 2026-12-03 第二批精简证据

本文件摘录自本机运行产物；不是完整日志或官方平台成绩。[测试记录](../BASIC_SECOND_BATCH.md)说明镜像、诊断行过滤及评分器限制。原始日志位于被忽略的 `build/basic-second/`。

- `build/basic-second/paired-baseline/qemu.log` SHA-256: `ad495895a3feafcaa8da4271bb915abc32b0b9ca6a198126208ab7cbc221793b`
- `build/basic-second/paired-baseline/judge-raw.log` SHA-256: `282a52e9966f8c87c643adcb79dcd0776e15894fc70179f22eb524dcd97ea529`
- `build/basic-second/paired-baseline/judge-user.log` SHA-256: `98476f0013869b33627cd8a003abb156226c1782c8b97b083f700a962796de15`
- `build/basic-second/post/qemu.log` SHA-256: `1bdc9641ad21489d8495a5942015845a9616b50e1683ebf46c4890479719d737`
- `build/basic-second/post/judge-raw.log` SHA-256: `6c4c7bb842c94ed71c1c0005cc5ead276545bf864d6935e522accf6185927ae2`
- `build/basic-second/post/judge-user.log` SHA-256: `2ad8abd5a41cae3c11c3b92c1abce8936f792e5f1b6b286c7892e2ac0ff87977`
- `build/basic-second/user/paired.img` SHA-256: `a5e53fc89e6ca212067af3e6bdd8d6e39be05a76a08036c6e517ef68eb64cac4`

| 测试 | 基线原始 | 基线去诊断 | 修复后原始 | 修复后去诊断 |
| --- | --- | --- | --- | --- |
| chdir | 1/3 | 3/3 | 1/3 | 3/3 |
| close | 2/2 | 2/2 | 2/2 | 2/2 |
| fstat | 3/3 | 3/3 | 3/3 | 3/3 |
| getdents | 1/5 | 5/5 | 1/5 | 5/5 |
| mkdir | 1/3 | 3/3 | 1/3 | 3/3 |
| openat | 1/4 | 2/4 | 1/4 | 4/4 |
| open | 0/3 | 0/3 | 3/3 | 3/3 |
| read | 3/3 | 3/3 | 3/3 | 3/3 |
| unlink | 1/2 | 2/2 | 1/2 | 2/2 |
| brk | 3/3 | 3/3 | 3/3 | 3/3 |
| write | 2/2 | 2/2 | 2/2 | 2/2 |
| getpid | 3/3 | 3/3 | 3/3 | 3/3 |
| gettimeofday | 3/3 | 3/3 | 3/3 | 3/3 |
| getppid | 2/2 | 2/2 | 2/2 | 2/2 |
| uname | 2/2 | 2/2 | 2/2 | 2/2 |
| getcwd | 2/2 | 2/2 | 2/2 | 2/2 |
| times | 6/6 | 6/6 | 6/6 | 6/6 |
| sleep | 2/2 | 2/2 | 2/2 | 2/2 |

## 修复后串口摘录

```text
261: BRK BOUNDARY PASS[  6.507254 0:2 starry:41] User task bbound exited with code: Some(0)
266: FORK HEAP PASS
273: EXEC HEAP PASS
280: EXEC FAILURE PRESERVATION PASS
287: TEST PASS
294: TEST PASS
305: TEST PASS
311: DIRFD PASS
313: [  8.013231 0:2 axhal::platform::riscv64_qemu_virt::misc:3] Shutting down...
```
