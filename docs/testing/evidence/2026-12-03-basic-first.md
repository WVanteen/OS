# 2026-12-03 RISC-V64 第一批精简证据

这是从本机历史产物提取的摘录，不是完整运行日志；本次文档整理未重新运行测试。参考版本 `8b58dd16d26d30f7c74d48d5832d870d3051b703`，QEMU/FAT32，命令与局限见 [第一批记录](../BASIC_FIRST_BATCH.md)。原始文件被 Git 忽略，克隆后不会自动存在；本证据记录其内容摘要而不是签名或独立验证。

- 原始 `build/basic-first/run/serial-plain.log` SHA-256：`74da52f39e0523d166450af09120ebcc9bfdd104b3f78945ba364dfbfacb455d`
- 原始 `build/basic-first/run/judge.log` SHA-256：`b387e6c9a40dfe5c11756ebc7700e1f8efb26246e568f040cc4711693e736188`
- 原始 `build/basic-first/run/qemu.status`：`0`

## 评分器原始结果摘录

```json
[
  {
    "name": "test_write",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          1,
          1
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          "Hello operating system contest.",
          "Hello operating system contest."
        ],
        "msg": ""
      }
    ],
    "all": 2,
    "passed": 2
  },
  {
    "name": "test_getpid",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          2,
          2
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          "getpid success.",
          "getpid success."
        ],
        "msg": ""
      },
      {
        "rep": ">",
        "res": true,
        "arg": [
          11,
          0
        ],
        "msg": ""
      }
    ],
    "all": 3,
    "passed": 3
  },
  {
    "name": "test_gettimeofday",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          3,
          3
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          "gettimeofday success.",
          "gettimeofday success."
        ],
        "msg": ""
      },
      {
        "rep": ">",
        "res": true,
        "arg": [
          25,
          0
        ],
        "msg": ""
      }
    ],
    "all": 3,
    "passed": 3
  },
  {
    "name": "test_brk",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          3,
          3
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          8256,
          8256
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          8320,
          8320
        ],
        "msg": ""
      }
    ],
    "all": 3,
    "passed": 3
  },
  {
    "name": "test_getppid",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          1,
          1
        ],
        "msg": ""
      },
      {
        "rep": "in",
        "res": true,
        "arg": [
          "  getppid success. ppid : ",
          "  getppid success. ppid : 1"
        ],
        "msg": ""
      }
    ],
    "all": 2,
    "passed": 2
  },
  {
    "name": "test_uname",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          1,
          1
        ],
        "msg": ""
      },
      {
        "rep": "in",
        "res": true,
        "arg": [
          "Uname: ",
          "Uname: Starry Starry - machine[0] 10.0.0 10.0.0 10.0.0 https://github.com/BattiestStone4/Starry-On-ArceOS"
        ],
        "msg": ""
      }
    ],
    "all": 2,
    "passed": 2
  },
  {
    "name": "test_getcwd",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          1,
          1
        ],
        "msg": ""
      },
      {
        "rep": "in",
        "res": true,
        "arg": [
          "getcwd: (.+) successfully!",
          [
            "getcwd: / successfully!"
          ]
        ],
        "msg": ""
      }
    ],
    "all": 2,
    "passed": 2
  },
  {
    "name": "test_times",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          2,
          2
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          "mytimes success",
          "mytimes success"
        ],
        "msg": ""
      },
      {
        "rep": ">=",
        "res": true,
        "arg": [
          2113915,
          0
        ],
        "msg": ""
      },
      {
        "rep": ">=",
        "res": true,
        "arg": [
          151,
          0
        ],
        "msg": ""
      },
      {
        "rep": ">=",
        "res": true,
        "arg": [
          2113915,
          0
        ],
        "msg": ""
      },
      {
        "rep": ">=",
        "res": true,
        "arg": [
          151,
          0
        ],
        "msg": ""
      }
    ],
    "all": 6,
    "passed": 6
  },
  {
    "name": "test_sleep",
    "results": [
      {
        "rep": ">=",
        "res": true,
        "arg": [
          1,
          1
        ],
        "msg": ""
      },
      {
        "rep": "=",
        "res": true,
        "arg": [
          "sleep success.",
          "sleep success."
        ],
        "msg": ""
      }
    ],
    "all": 2,
    "passed": 2
  }
]
```

## 串口日志摘录（行号对应去色日志）

```text
128: [  1.432521 0:2 starry:41] User task getppid exited with code: Some(0)
134: [  1.678945 0:2 starry:41] User task uname exited with code: Some(0)
140: [  1.881119 0:2 starry:41] User task getcwd exited with code: Some(0)
147: [  2.116501 0:2 starry:41] User task times exited with code: Some(0)
153: [  3.365135 0:2 starry:41] User task sleep exited with code: Some(0)
161: [  3.839748 0:2 starry:41] User task brk exited with code: Some(0)
167: [  4.579516 0:2 starry:41] User task write exited with code: Some(0)
174: [  4.733124 0:2 starry:41] User task getpid exited with code: Some(0)
182: [  4.889074 0:2 starry:41] User task gettimeofday exited with code: Some(0)
187: BRK BOUNDARY PASS[  5.272247 0:2 starry:41] User task bbound exited with code: Some(0)
192: FORK HEAP PASS
193: [  5.441917 0:2 starry:41] User task bfork exited with code: Some(0)
199: EXEC HEAP PASS
200: [  5.717105 0:2 starry:41] User task exgood exited with code: Some(0)
206: EXEC FAILURE PRESERVATION PASS
207: [  5.946161 0:2 starry:41] User task exfail exited with code: Some(0)
213: TEST PASS
214: [  6.103840 0:2 starry:41] User task case1 exited with code: Some(0)
220: TEST PASS
221: [  6.277405 0:2 starry:41] User task case2 exited with code: Some(0)
231: TEST PASS
232: [  6.445322 0:2 starry:41] User task case3 exited with code: Some(0)
233: [  6.445947 0:2 axhal::platform::riscv64_qemu_virt::misc:3] Shutting down...
```
