# 第三方来源与许可证声明

## 项目与测试来源

- 本地 Starry-next 实际基线仓库：<https://gitlab.eduxiji.net/Azure_stars/starry-next.git>，基线 commit `4c6903790285a39e6f29933c63739f8185a18b8a`。相关上游：<https://github.com/arceos-org/starry-next>。
- ArceOS：<https://github.com/arceos-org/arceos>。本地 `src/starry-next/arceos/Cargo.toml` 声明 `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0`；对应文本位于该目录的 `LICENSE.GPLv3`、`LICENSE.Apache2`、`LICENSE.MulanPSL2`，并保留 `LICENSE.MulanPubL2`。具体组件仍须检查自身声明。
- 官方测试仓库：<https://github.com/oscomp/testsuits-for-oskernel.git>，本地分支 `pre-2025`，固定 commit `8b58dd16d26d30f7c74d48d5832d870d3051b703`。测试仓库位于被忽略的 `references/`，不随本仓库提交。
- 本地另有测试协作仓库 <https://github.com/oscomp/oskernel-testsuits-cooperation>，`master`，commit `44fa7ac65f292580c3974a8252f533c4484ebe6b`；环境参考 <https://github.com/zhouzhouyi-hub/os-contest-image.git>，commit `7e6dc2a240d763993ca38ca9041d33a31a1b0fee`，均位于 `references/`。

## 适用范围与待解决事项

原有第三方代码保留其适用的许可证和版权声明。团队有权授权的新增代码采用 GPL-3.0-or-later；导师同意项目采用 GPL 3.0，不等同于已取得所有第三方代码的重新分发授权。Starry-next 旧版顶层许可证尚未明确核实，不能假定其授权；应向上游权利人确认。

下表摘录各 vendor 包 `Cargo.toml` 中的包名、版本和 `license` 声明，并列出包目录中发现的许可证或通知文件；它不是完整版权清单，也不证明这些声明已经逐项核实或满足分发义务。未发现文件不必然表示没有授权，应核实原始包、上游仓库及适用文本，并保留各源码中的版权和 SPDX 声明。

特别需要核实 `linked_list`：其清单声明 `GPL-2.0-or-later`，源码存在 `GPL-2.0` SPDX 标记，本地包内未发现许可证文本；应确认逐文件的确切授权及与 GPL-3.0-or-later 分发的兼容性，不能仅凭包级声明判断。其他缺少文本的包也需逐项补齐或确认适用的许可证文本、通知和版权要求。表中 Unicode、LLVM exception、MPL 等附加或不同条款亦须按各自范围核查；不据此断言所有依赖已兼容。公开分发前需解决上述问题。

## Vendor 清单

路径相对于仓库根目录；“未发现”仅指扫描文件名以 LICENSE、COPYING 或 NOTICE 开头的文件。名称相同的不同版本分别列出。

| 包名（目录） | 版本 | Cargo 声明的许可证 | 发现的许可或通知文件 |
| --- | --- | --- | --- |
| `aarch64-cpu` (`aarch64-cpu`) | `9.4.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/aarch64-cpu/LICENSE-APACHE`<br>`src/starry-next/vendor/aarch64-cpu/LICENSE-MIT` |
| `aho-corasick` (`aho-corasick`) | `1.1.3` | `Unlicense OR MIT` | `src/starry-next/vendor/aho-corasick/COPYING`<br>`src/starry-next/vendor/aho-corasick/LICENSE-MIT` |
| `allocator` (`allocator`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `arm_gicv2` (`arm_gicv2`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `arm_pl011` (`arm_pl011`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `atomic-polyfill` (`atomic-polyfill`) | `1.0.3` | `MIT OR Apache-2.0` | `src/starry-next/vendor/atomic-polyfill/LICENSE-APACHE`<br>`src/starry-next/vendor/atomic-polyfill/LICENSE-MIT` |
| `autocfg` (`autocfg`) | `1.4.0` | `Apache-2.0 OR MIT` | `src/starry-next/vendor/autocfg/LICENSE-APACHE`<br>`src/starry-next/vendor/autocfg/LICENSE-MIT` |
| `axdriver_base` (`axdriver_base`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axdriver_block` (`axdriver_block`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axdriver_net` (`axdriver_net`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axdriver_pci` (`axdriver_pci`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axdriver_virtio` (`axdriver_virtio`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axerrno` (`axerrno`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axfs_devfs` (`axfs_devfs`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axfs_ramfs` (`axfs_ramfs`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axfs_vfs` (`axfs_vfs`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `axio` (`axio`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `base64` (`base64`) | `0.13.1` | `MIT/Apache-2.0` | `src/starry-next/vendor/base64/LICENSE-APACHE`<br>`src/starry-next/vendor/base64/LICENSE-MIT` |
| `bindgen` (`bindgen`) | `0.69.5` | `BSD-3-Clause` | `src/starry-next/vendor/bindgen/LICENSE` |
| `bit` (`bit`) | `0.1.1` | `MIT/Apache-2.0` | `src/starry-next/vendor/bit/LICENSE-APACHE`<br>`src/starry-next/vendor/bit/LICENSE-MIT` |
| `bit_field` (`bit_field`) | `0.10.2` | `Apache-2.0/MIT` | `src/starry-next/vendor/bit_field/LICENSE-APACHE`<br>`src/starry-next/vendor/bit_field/LICENSE-MIT` |
| `bitflags` (`bitflags`) | `2.6.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/bitflags/LICENSE-APACHE`<br>`src/starry-next/vendor/bitflags/LICENSE-MIT` |
| `bitflags` (`bitflags-1.3.2`) | `1.3.2` | `MIT/Apache-2.0` | `src/starry-next/vendor/bitflags-1.3.2/LICENSE-APACHE`<br>`src/starry-next/vendor/bitflags-1.3.2/LICENSE-MIT` |
| `bitmap-allocator` (`bitmap-allocator`) | `0.1.0` | `MIT` | `src/starry-next/vendor/bitmap-allocator/LICENSE` |
| `bitmaps` (`bitmaps`) | `3.2.1` | `MPL-2.0+` | 未发现；待核实 |
| `byteorder` (`byteorder`) | `1.5.0` | `Unlicense OR MIT` | `src/starry-next/vendor/byteorder/COPYING`<br>`src/starry-next/vendor/byteorder/LICENSE-MIT` |
| `cap_access` (`cap_access`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `cexpr` (`cexpr`) | `0.6.0` | `Apache-2.0/MIT` | `src/starry-next/vendor/cexpr/LICENSE-APACHE`<br>`src/starry-next/vendor/cexpr/LICENSE-MIT` |
| `cfg-if` (`cfg-if`) | `1.0.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/cfg-if/LICENSE-APACHE`<br>`src/starry-next/vendor/cfg-if/LICENSE-MIT` |
| `chrono` (`chrono`) | `0.4.38` | `MIT OR Apache-2.0` | `src/starry-next/vendor/chrono/LICENSE.txt` |
| `clang-sys` (`clang-sys`) | `1.8.1` | `Apache-2.0` | `src/starry-next/vendor/clang-sys/LICENSE.txt` |
| `const-default` (`const-default`) | `1.0.0` | `MIT` | `src/starry-next/vendor/const-default/LICENSE` |
| `crate_interface` (`crate_interface`) | `0.1.3` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `critical-section` (`critical-section`) | `1.2.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/critical-section/LICENSE-APACHE`<br>`src/starry-next/vendor/critical-section/LICENSE-MIT` |
| `ctor_bare` (`ctor_bare`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `ctor_bare_macros` (`ctor_bare_macros`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `defmt` (`defmt`) | `0.3.10` | `MIT OR Apache-2.0` | 未发现；待核实 |
| `defmt-macros` (`defmt-macros`) | `0.4.0` | `MIT OR Apache-2.0` | 未发现；待核实 |
| `defmt-parser` (`defmt-parser`) | `0.4.1` | `MIT OR Apache-2.0` | 未发现；待核实 |
| `dw_apb_uart` (`dw_apb_uart`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `either` (`either`) | `1.13.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/either/LICENSE-APACHE`<br>`src/starry-next/vendor/either/LICENSE-MIT` |
| `embedded-hal` (`embedded-hal`) | `1.0.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/embedded-hal/LICENSE-APACHE`<br>`src/starry-next/vendor/embedded-hal/LICENSE-MIT` |
| `enumn` (`enumn`) | `0.1.14` | `MIT OR Apache-2.0` | `src/starry-next/vendor/enumn/LICENSE-APACHE`<br>`src/starry-next/vendor/enumn/LICENSE-MIT` |
| `equivalent` (`equivalent`) | `1.0.1` | `Apache-2.0 OR MIT` | `src/starry-next/vendor/equivalent/LICENSE-APACHE`<br>`src/starry-next/vendor/equivalent/LICENSE-MIT` |
| `errno` (`errno`) | `0.3.10` | `MIT OR Apache-2.0` | `src/starry-next/vendor/errno/LICENSE-APACHE`<br>`src/starry-next/vendor/errno/LICENSE-MIT` |
| `fatfs` (`fatfs`) | `0.4.0` | `MIT` | `src/starry-next/vendor/fatfs/LICENSE.txt` |
| `flatten_objects` (`flatten_objects`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `glob` (`glob`) | `0.3.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/glob/LICENSE-APACHE`<br>`src/starry-next/vendor/glob/LICENSE-MIT` |
| `handler_table` (`handler_table`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `hash32` (`hash32`) | `0.2.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/hash32/LICENSE-APACHE`<br>`src/starry-next/vendor/hash32/LICENSE-MIT` |
| `hashbrown` (`hashbrown`) | `0.15.2` | `MIT OR Apache-2.0` | `src/starry-next/vendor/hashbrown/LICENSE-APACHE`<br>`src/starry-next/vendor/hashbrown/LICENSE-MIT` |
| `heapless` (`heapless`) | `0.7.17` | `MIT OR Apache-2.0` | `src/starry-next/vendor/heapless/LICENSE-APACHE`<br>`src/starry-next/vendor/heapless/LICENSE-MIT` |
| `home` (`home`) | `0.5.9` | `MIT OR Apache-2.0` | `src/starry-next/vendor/home/LICENSE-APACHE`<br>`src/starry-next/vendor/home/LICENSE-MIT` |
| `indexmap` (`indexmap`) | `2.7.0` | `Apache-2.0 OR MIT` | `src/starry-next/vendor/indexmap/LICENSE-APACHE`<br>`src/starry-next/vendor/indexmap/LICENSE-MIT` |
| `int_ratio` (`int_ratio`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `itertools` (`itertools`) | `0.12.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/itertools/LICENSE-APACHE`<br>`src/starry-next/vendor/itertools/LICENSE-MIT` |
| `kernel-elf-parser` (`kernel-elf-parser`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `kernel_guard` (`kernel_guard`) | `0.1.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `kspin` (`kspin`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `lazy_static` (`lazy_static`) | `1.5.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/lazy_static/LICENSE-APACHE`<br>`src/starry-next/vendor/lazy_static/LICENSE-MIT` |
| `lazycell` (`lazycell`) | `1.3.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/lazycell/LICENSE-APACHE`<br>`src/starry-next/vendor/lazycell/LICENSE-MIT` |
| `lazyinit` (`lazyinit`) | `0.2.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `libc` (`libc`) | `0.2.167` | `MIT OR Apache-2.0` | `src/starry-next/vendor/libc/LICENSE-APACHE`<br>`src/starry-next/vendor/libc/LICENSE-MIT` |
| `libloading` (`libloading`) | `0.8.6` | `ISC` | `src/starry-next/vendor/libloading/LICENSE` |
| `linked_list` (`linked_list`) | `0.1.0` | `GPL-2.0-or-later` | 未发现；待核实 |
| `linkme` (`linkme`) | `0.3.31` | `MIT OR Apache-2.0` | `src/starry-next/vendor/linkme/LICENSE-APACHE`<br>`src/starry-next/vendor/linkme/LICENSE-MIT` |
| `linkme-impl` (`linkme-impl`) | `0.3.31` | `MIT OR Apache-2.0` | 未发现；待核实 |
| `linux-raw-sys` (`linux-raw-sys`) | `0.4.14` | `Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT` | `src/starry-next/vendor/linux-raw-sys/LICENSE-APACHE`<br>`src/starry-next/vendor/linux-raw-sys/LICENSE-Apache-2.0_WITH_LLVM-exception`<br>`src/starry-next/vendor/linux-raw-sys/LICENSE-MIT` |
| `lock_api` (`lock_api`) | `0.4.12` | `MIT OR Apache-2.0` | `src/starry-next/vendor/lock_api/LICENSE-APACHE`<br>`src/starry-next/vendor/lock_api/LICENSE-MIT` |
| `log` (`log`) | `0.4.22` | `MIT OR Apache-2.0` | `src/starry-next/vendor/log/LICENSE-APACHE`<br>`src/starry-next/vendor/log/LICENSE-MIT` |
| `managed` (`managed`) | `0.8.0` | `0BSD` | `src/starry-next/vendor/managed/LICENSE-0BSD.txt` |
| `memchr` (`memchr`) | `2.7.4` | `Unlicense OR MIT` | `src/starry-next/vendor/memchr/COPYING`<br>`src/starry-next/vendor/memchr/LICENSE-MIT` |
| `memory_addr` (`memory_addr`) | `0.3.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `memory_set` (`memory_set`) | `0.3.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `minimal-lexical` (`minimal-lexical`) | `0.2.1` | `MIT/Apache-2.0` | `src/starry-next/vendor/minimal-lexical/LICENSE-APACHE`<br>`src/starry-next/vendor/minimal-lexical/LICENSE-MIT`<br>`src/starry-next/vendor/minimal-lexical/LICENSE.md` |
| `nom` (`nom`) | `7.1.3` | `MIT` | `src/starry-next/vendor/nom/LICENSE` |
| `num-traits` (`num-traits`) | `0.2.19` | `MIT OR Apache-2.0` | `src/starry-next/vendor/num-traits/LICENSE-APACHE`<br>`src/starry-next/vendor/num-traits/LICENSE-MIT` |
| `num_enum` (`num_enum`) | `0.7.3` | `BSD-3-Clause OR MIT OR Apache-2.0` | `src/starry-next/vendor/num_enum/LICENSE-APACHE`<br>`src/starry-next/vendor/num_enum/LICENSE-BSD`<br>`src/starry-next/vendor/num_enum/LICENSE-MIT` |
| `num_enum_derive` (`num_enum_derive`) | `0.7.3` | `BSD-3-Clause OR MIT OR Apache-2.0` | `src/starry-next/vendor/num_enum_derive/LICENSE-APACHE`<br>`src/starry-next/vendor/num_enum_derive/LICENSE-BSD`<br>`src/starry-next/vendor/num_enum_derive/LICENSE-MIT` |
| `numeric-enum-macro` (`numeric-enum-macro`) | `0.2.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/numeric-enum-macro/LICENSE-APACHE`<br>`src/starry-next/vendor/numeric-enum-macro/LICENSE-MIT` |
| `once_cell` (`once_cell`) | `1.20.2` | `MIT OR Apache-2.0` | `src/starry-next/vendor/once_cell/LICENSE-APACHE`<br>`src/starry-next/vendor/once_cell/LICENSE-MIT` |
| `page_table_entry` (`page_table_entry`) | `0.4.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `page_table_multiarch` (`page_table_multiarch`) | `0.4.1` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `paste` (`paste`) | `1.0.15` | `MIT OR Apache-2.0` | `src/starry-next/vendor/paste/LICENSE-APACHE`<br>`src/starry-next/vendor/paste/LICENSE-MIT` |
| `percpu` (`percpu`) | `0.1.5` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `percpu_macros` (`percpu_macros`) | `0.1.5` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `prettyplease` (`prettyplease`) | `0.2.25` | `MIT OR Apache-2.0` | `src/starry-next/vendor/prettyplease/LICENSE-APACHE`<br>`src/starry-next/vendor/prettyplease/LICENSE-MIT` |
| `proc-macro-error-attr2` (`proc-macro-error-attr2`) | `2.0.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/proc-macro-error-attr2/LICENSE-APACHE`<br>`src/starry-next/vendor/proc-macro-error-attr2/LICENSE-MIT` |
| `proc-macro-error2` (`proc-macro-error2`) | `2.0.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/proc-macro-error2/LICENSE-APACHE`<br>`src/starry-next/vendor/proc-macro-error2/LICENSE-MIT` |
| `proc-macro2` (`proc-macro2`) | `1.0.92` | `MIT OR Apache-2.0` | `src/starry-next/vendor/proc-macro2/LICENSE-APACHE`<br>`src/starry-next/vendor/proc-macro2/LICENSE-MIT` |
| `quote` (`quote`) | `1.0.37` | `MIT OR Apache-2.0` | `src/starry-next/vendor/quote/LICENSE-APACHE`<br>`src/starry-next/vendor/quote/LICENSE-MIT` |
| `raw-cpuid` (`raw-cpuid`) | `11.2.0` | `MIT` | `src/starry-next/vendor/raw-cpuid/LICENSE.md` |
| `raw-cpuid` (`raw-cpuid-10.7.0`) | `10.7.0` | `MIT` | `src/starry-next/vendor/raw-cpuid-10.7.0/LICENSE.md` |
| `regex` (`regex`) | `1.11.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/regex/LICENSE-APACHE`<br>`src/starry-next/vendor/regex/LICENSE-MIT` |
| `regex-automata` (`regex-automata`) | `0.4.9` | `MIT OR Apache-2.0` | `src/starry-next/vendor/regex-automata/LICENSE-APACHE`<br>`src/starry-next/vendor/regex-automata/LICENSE-MIT` |
| `regex-syntax` (`regex-syntax`) | `0.8.5` | `MIT OR Apache-2.0` | `src/starry-next/vendor/regex-syntax/LICENSE-APACHE`<br>`src/starry-next/vendor/regex-syntax/LICENSE-MIT`<br>`src/starry-next/vendor/regex-syntax/src/unicode_tables/LICENSE-UNICODE` |
| `riscv` (`riscv`) | `0.11.1` | `ISC` | 未发现；待核实 |
| `rlsf` (`rlsf`) | `0.2.1` | `MIT/Apache-2.0` | 未发现；待核实 |
| `rustc-hash` (`rustc-hash`) | `1.1.0` | `Apache-2.0/MIT` | `src/starry-next/vendor/rustc-hash/LICENSE-APACHE`<br>`src/starry-next/vendor/rustc-hash/LICENSE-MIT` |
| `rustc_version` (`rustc_version`) | `0.4.1` | `MIT OR Apache-2.0` | `src/starry-next/vendor/rustc_version/LICENSE-APACHE`<br>`src/starry-next/vendor/rustc_version/LICENSE-MIT` |
| `rustix` (`rustix`) | `0.38.41` | `Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT` | `src/starry-next/vendor/rustix/LICENSE-APACHE`<br>`src/starry-next/vendor/rustix/LICENSE-Apache-2.0_WITH_LLVM-exception`<br>`src/starry-next/vendor/rustix/LICENSE-MIT` |
| `rustversion` (`rustversion`) | `1.0.18` | `MIT OR Apache-2.0` | `src/starry-next/vendor/rustversion/LICENSE-APACHE`<br>`src/starry-next/vendor/rustversion/LICENSE-MIT` |
| `sbi-rt` (`sbi-rt`) | `0.0.3` | `MulanPSL-2.0 OR MIT` | `src/starry-next/vendor/sbi-rt/LICENSE-MIT`<br>`src/starry-next/vendor/sbi-rt/LICENSE-MULAN` |
| `sbi-spec` (`sbi-spec`) | `0.0.7` | `MulanPSL-2.0 OR MIT` | `src/starry-next/vendor/sbi-spec/LICENSE-MIT`<br>`src/starry-next/vendor/sbi-spec/LICENSE-MULAN` |
| `scheduler` (`scheduler`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `scopeguard` (`scopeguard`) | `1.2.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/scopeguard/LICENSE-APACHE`<br>`src/starry-next/vendor/scopeguard/LICENSE-MIT` |
| `semver` (`semver`) | `1.0.24` | `MIT OR Apache-2.0` | `src/starry-next/vendor/semver/LICENSE-APACHE`<br>`src/starry-next/vendor/semver/LICENSE-MIT` |
| `serde` (`serde`) | `1.0.215` | `MIT OR Apache-2.0` | `src/starry-next/vendor/serde/LICENSE-APACHE`<br>`src/starry-next/vendor/serde/LICENSE-MIT` |
| `serde_derive` (`serde_derive`) | `1.0.215` | `MIT OR Apache-2.0` | `src/starry-next/vendor/serde_derive/LICENSE-APACHE`<br>`src/starry-next/vendor/serde_derive/LICENSE-MIT` |
| `shlex` (`shlex`) | `1.3.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/shlex/LICENSE-APACHE`<br>`src/starry-next/vendor/shlex/LICENSE-MIT` |
| `smoltcp` (`smoltcp`) | `0.10.0` | `0BSD` | `src/starry-next/vendor/smoltcp/LICENSE-0BSD.txt` |
| `spin` (`spin`) | `0.9.8` | `MIT` | `src/starry-next/vendor/spin/LICENSE` |
| `stable_deref_trait` (`stable_deref_trait`) | `1.2.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/stable_deref_trait/LICENSE-APACHE`<br>`src/starry-next/vendor/stable_deref_trait/LICENSE-MIT` |
| `static_assertions` (`static_assertions`) | `1.1.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/static_assertions/LICENSE-APACHE`<br>`src/starry-next/vendor/static_assertions/LICENSE-MIT` |
| `svgbobdoc` (`svgbobdoc`) | `0.3.0` | `MIT/Apache-2.0` | `src/starry-next/vendor/svgbobdoc/LICENSE-APACHE`<br>`src/starry-next/vendor/svgbobdoc/LICENSE-MIT` |
| `syn` (`syn`) | `2.0.90` | `MIT OR Apache-2.0` | `src/starry-next/vendor/syn/LICENSE-APACHE`<br>`src/starry-next/vendor/syn/LICENSE-MIT` |
| `syn` (`syn-1.0.109`) | `1.0.109` | `MIT OR Apache-2.0` | `src/starry-next/vendor/syn-1.0.109/LICENSE-APACHE`<br>`src/starry-next/vendor/syn-1.0.109/LICENSE-MIT` |
| `syscalls` (`syscalls`) | `0.6.18` | `BSD-2-Clause` | `src/starry-next/vendor/syscalls/LICENSE` |
| `thiserror` (`thiserror`) | `2.0.8` | `MIT OR Apache-2.0` | `src/starry-next/vendor/thiserror/LICENSE-APACHE`<br>`src/starry-next/vendor/thiserror/LICENSE-MIT` |
| `thiserror-impl` (`thiserror-impl`) | `2.0.8` | `MIT OR Apache-2.0` | `src/starry-next/vendor/thiserror-impl/LICENSE-APACHE`<br>`src/starry-next/vendor/thiserror-impl/LICENSE-MIT` |
| `timer_list` (`timer_list`) | `0.1.0` | `GPL-3.0-or-later OR Apache-2.0 OR MulanPSL-2.0` | 未发现；待核实 |
| `tock-registers` (`tock-registers`) | `0.8.1` | `MIT/Apache-2.0` | 未发现；待核实 |
| `toml_datetime` (`toml_datetime`) | `0.6.8` | `MIT OR Apache-2.0` | `src/starry-next/vendor/toml_datetime/LICENSE-APACHE`<br>`src/starry-next/vendor/toml_datetime/LICENSE-MIT` |
| `toml_edit` (`toml_edit`) | `0.22.22` | `MIT OR Apache-2.0` | `src/starry-next/vendor/toml_edit/LICENSE-APACHE`<br>`src/starry-next/vendor/toml_edit/LICENSE-MIT` |
| `unicode-ident` (`unicode-ident`) | `1.0.14` | `(MIT OR Apache-2.0) AND Unicode-3.0` | `src/starry-next/vendor/unicode-ident/LICENSE-APACHE`<br>`src/starry-next/vendor/unicode-ident/LICENSE-MIT`<br>`src/starry-next/vendor/unicode-ident/LICENSE-UNICODE` |
| `unicode-width` (`unicode-width`) | `0.1.14` | `MIT OR Apache-2.0` | `src/starry-next/vendor/unicode-width/LICENSE-APACHE`<br>`src/starry-next/vendor/unicode-width/LICENSE-MIT` |
| `virtio-drivers` (`virtio-drivers`) | `0.7.5` | `MIT` | `src/starry-next/vendor/virtio-drivers/LICENSE` |
| `volatile` (`volatile`) | `0.4.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/volatile/LICENSE-APACHE`<br>`src/starry-next/vendor/volatile/LICENSE-MIT` |
| `which` (`which`) | `4.4.2` | `MIT` | `src/starry-next/vendor/which/LICENSE.txt` |
| `windows-sys` (`windows-sys`) | `0.59.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows-sys/license-apache-2.0`<br>`src/starry-next/vendor/windows-sys/license-mit` |
| `windows-sys` (`windows-sys-0.52.0`) | `0.52.0` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows-sys-0.52.0/license-apache-2.0`<br>`src/starry-next/vendor/windows-sys-0.52.0/license-mit` |
| `windows-targets` (`windows-targets`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows-targets/license-apache-2.0`<br>`src/starry-next/vendor/windows-targets/license-mit` |
| `windows_aarch64_gnullvm` (`windows_aarch64_gnullvm`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_aarch64_gnullvm/license-apache-2.0`<br>`src/starry-next/vendor/windows_aarch64_gnullvm/license-mit` |
| `windows_aarch64_msvc` (`windows_aarch64_msvc`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_aarch64_msvc/license-apache-2.0`<br>`src/starry-next/vendor/windows_aarch64_msvc/license-mit` |
| `windows_i686_gnu` (`windows_i686_gnu`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_i686_gnu/license-apache-2.0`<br>`src/starry-next/vendor/windows_i686_gnu/license-mit` |
| `windows_i686_gnullvm` (`windows_i686_gnullvm`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_i686_gnullvm/license-apache-2.0`<br>`src/starry-next/vendor/windows_i686_gnullvm/license-mit` |
| `windows_i686_msvc` (`windows_i686_msvc`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_i686_msvc/license-apache-2.0`<br>`src/starry-next/vendor/windows_i686_msvc/license-mit` |
| `windows_x86_64_gnu` (`windows_x86_64_gnu`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_x86_64_gnu/license-apache-2.0`<br>`src/starry-next/vendor/windows_x86_64_gnu/license-mit` |
| `windows_x86_64_gnullvm` (`windows_x86_64_gnullvm`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_x86_64_gnullvm/license-apache-2.0`<br>`src/starry-next/vendor/windows_x86_64_gnullvm/license-mit` |
| `windows_x86_64_msvc` (`windows_x86_64_msvc`) | `0.52.6` | `MIT OR Apache-2.0` | `src/starry-next/vendor/windows_x86_64_msvc/license-apache-2.0`<br>`src/starry-next/vendor/windows_x86_64_msvc/license-mit` |
| `winnow` (`winnow`) | `0.6.20` | `MIT` | `src/starry-next/vendor/winnow/LICENSE-MIT` |
| `x2apic` (`x2apic`) | `0.4.3` | `MIT/Apache-2.0` | `src/starry-next/vendor/x2apic/LICENSE-APACHE`<br>`src/starry-next/vendor/x2apic/LICENSE-MIT` |
| `x86` (`x86`) | `0.52.0` | `MIT` | `src/starry-next/vendor/x86/LICENSE` |
| `x86_64` (`x86_64`) | `0.15.1` | `MIT/Apache-2.0` | `src/starry-next/vendor/x86_64/LICENSE-APACHE`<br>`src/starry-next/vendor/x86_64/LICENSE-MIT` |
| `x86_64` (`x86_64-0.14.12`) | `0.14.12` | `MIT/Apache-2.0` | `src/starry-next/vendor/x86_64-0.14.12/LICENSE-APACHE`<br>`src/starry-next/vendor/x86_64-0.14.12/LICENSE-MIT` |
| `xmas-elf` (`xmas-elf`) | `0.9.1` | `Apache-2.0 OR MIT` | `src/starry-next/vendor/xmas-elf/LICENSE.md` |
| `zero` (`zero`) | `0.1.3` | `Apache-2.0 OR MIT` | `src/starry-next/vendor/zero/LICENSE.md` |
| `zerocopy` (`zerocopy`) | `0.7.35` | `BSD-2-Clause OR Apache-2.0 OR MIT` | `src/starry-next/vendor/zerocopy/LICENSE-APACHE`<br>`src/starry-next/vendor/zerocopy/LICENSE-BSD`<br>`src/starry-next/vendor/zerocopy/LICENSE-MIT`<br>`src/starry-next/vendor/zerocopy/src/third_party/rust/LICENSE-APACHE`<br>`src/starry-next/vendor/zerocopy/src/third_party/rust/LICENSE-MIT` |
| `zerocopy-derive` (`zerocopy-derive`) | `0.7.35` | `BSD-2-Clause OR Apache-2.0 OR MIT` | `src/starry-next/vendor/zerocopy-derive/LICENSE-APACHE`<br>`src/starry-next/vendor/zerocopy-derive/LICENSE-BSD`<br>`src/starry-next/vendor/zerocopy-derive/LICENSE-MIT` |
