# 2026-12-03 日志兼容性精简证据

原始 QEMU 文件直接交固定测试评分器；未经过日志过滤。非完整日志，方法和限制见 [测试记录](../LOG_OUTPUT_COMPAT.md)。

- `build/log-compat/release/qemu.raw` SHA-256 `bc90eabeeb8915bb9677c917737f78d6001d1ff1150257f813f7966917fc3b02`
- `build/log-compat/release/judge.json` SHA-256 `fac6e7240445bf2bd902ab0c07165e0f363e019dcbf24f8fa8a555919321a6a7`
- `build/log-compat/debug/qemu.raw` SHA-256 `53f975701aee45fbed535bf44937277cf716cf0d3f518f5e229a948ff317dddd`
- `build/log-compat/panic/qemu.raw` SHA-256 `dab6dea6d728be24fa9f923689d3fc9ef3c1976d62823605a144fdeaa9240d23`
- `build/log-compat/fault/qemu.raw` SHA-256 `d371826822f9f5f7ad2b7be46745afbe02325c942d4e66174cef9cd3145dae06`

| 测例 | 直接评分 |
| --- | --- |
| brk | 3/3 |
| write | 2/2 |
| getpid | 3/3 |
| gettimeofday | 3/3 |
| getppid | 2/2 |
| uname | 2/2 |
| getcwd | 2/2 |
| times | 6/6 |
| sleep | 2/2 |
| open | 3/3 |
| openat | 4/4 |
| close | 2/2 |
| read | 3/3 |
| fstat | 3/3 |
| chdir | 3/3 |
| mkdir | 3/3 |
| getdents | 5/5 |
| unlink | 2/2 |

QEMU 退出状态：release、debug、panic 故障注入、用户缺页故障注入均为 0；不能仅凭 QEMU 状态断言测试成功。原始输出中专项标记包括 `BRK BOUNDARY PASS`、`FORK HEAP PASS`、`EXEC HEAP PASS`、`EXEC FAILURE PRESERVATION PASS`、3 次 `TEST PASS` 和 `DIRFD PASS`。panic 与缺页注入分别在其原始日志中显示 `panicked at` 和 `segmentation fault`。
