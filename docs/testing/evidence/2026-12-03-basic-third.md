# 2026-12-03 第三批精简测试证据

原始文件未经日志过滤；完整方法和局限见 [记录](../BASIC_THIRD_BATCH.md)。原始文件位于被忽略的 build 目录。

- `build/basic-third/baseline/qemu.raw` SHA-256 `8b1d5beeb9ca1267522996526ad628800c8e737186d79cf5aa7d32fb45e27961`
- `build/basic-third/baseline/judge.json` SHA-256 `cac02bea82831213291f7702a485d7d48b9601a69239d4a29435435b96c6e9f9`
- `build/basic-third/diff-before/qemu.raw` SHA-256 `1216cd5aca4a29643f3aef1dcfcaf1a6110e58b57c0259ca75647b81b7c82bda`
- `build/basic-third/post/qemu.raw` SHA-256 `7313e833c7223daf82bdd08143bed2d14425fbb1aa54e92199ce9b712a6341e7`
- `build/basic-third/post/judge.json` SHA-256 `898ce59cdd3093cd2f851f44e1c050aaa1885713949e0c10c13b012a20dfe1c5`
- `build/basic-third/debug/final2.raw` SHA-256 `655c55885ad72ee305af50d659da68fb6ea91b10b9e228adc407975a1fea9c57`
- `build/basic-third/host/diff.log` SHA-256 `2aba21cc97b35e6295aff0c0acf0dd6dc8a055fcaab195b4cc89dbf348b264db`
- `build/basic-third/host/short.log` SHA-256 `a202301200a6beb12f1de1cce27ab2a8a2a95c02938d0a680ac233dabf550132`
- `build/basic-third/host/more.log` SHA-256 `ffcfc1a9290d7c61cfc7d4ff985924be6635a05758703c58be1fde05046c63c3`

| 测试 | 原始串口直接判分 |
| --- | --- |
| dup | 2/2 |
| dup2 | 2/2 |
| pipe | 4/4 |
| chdir | 3/3 |
| close | 2/2 |
| fstat | 3/3 |
| getdents | 5/5 |
| mkdir | 3/3 |
| openat | 4/4 |
| open | 3/3 |
| read | 3/3 |
| unlink | 2/2 |
| brk | 3/3 |
| write | 2/2 |
| getpid | 3/3 |
| gettimeofday | 3/3 |
| getppid | 2/2 |
| uname | 2/2 |
| getcwd | 2/2 |
| times | 6/6 |
| sleep | 2/2 |

Linux 参考三项测试通过；内核修改前差分失败、短读超时；修改后差分、短读及额外测试通过。具体标志差异和 SIGPIPE 限制见专项记录。
