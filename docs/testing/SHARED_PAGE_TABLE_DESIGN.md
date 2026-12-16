# 共享页表所有权协议设计

审查日期 2026-12-16，TASK-04D-4B-FOLLOWUP-2A-5。人员待填写，人工审核待确认。基线 HEAD `35480cc84c3a4bdd9e5ec1f2a1894eb6c4008540`。本轮只读源码并编写本文，未运行QEMU、未修改内核或补丁。静态结论与既有隔离实验分开。

## 已有证据与边界

既有 [隔离实验报告](../../build/task-04d-4b-followup-2a-4/SHARED_PAGE_TABLE_OWNERSHIP.md) 记录两个真实用户 AddrSpace 的root不同，高半区根项指向同一 `0x80317000` 中间表。先后独立运行A先销毁、B先销毁，各自首次Drop的释放入口记录该共享帧一次，Drop返回时另一root仍有同一项。用户页单个地址的中间帧、数据帧不同。首次发现错误释放后停止，未销毁第二对象，**没有实测双重释放、最终泄漏或构造失败**。实验中存活空间对kernel基地址的query没有销毁前对照，不能以该结果证明映射变化。实验根项来自同一kernel空间，不是A复制给B。完整原始串口在 `build/task-04d-4b-followup-2a-4/runs/{forward,reverse}/qemu.raw`，build目录被Git忽略，新克隆不会获得。

## 实际调用与释放链

本轮对整个 `src/starry-next` 搜索 `.copy_from(`。与 PageTable64 类型直接相关的静态调用有两处，均在 `arceos/modules/axmm/src/aspace.rs`，第109行 `AddrSpace::copy_mappings_from` 和第388行 `clone_or_err`。其余搜索结果是注释或virtio原始指针的同名方法。前者的项目内调用为 `axmm/src/lib.rs:50-55` 的 `new_user_aspace`，来源是 `kernel_aspace().lock()`；`src/mm.rs:21` 是用户加载入口。后者直接从 `KERNEL_ASPACE.lock()` 复制。公开API及外部用户可能调用 `copy_mappings_from`，不能把项目内搜索等同于对任意下游的保证。

`axmm/src/lib.rs:34-46` 的 new_kernel_aspace 创建内核AddrSpace并对物理区域执行map_linear；`lib.rs:74-80` 将其放入静态 `LazyInit<SpinNoIrq<AddrSpace>>` 并设置当前页表根。代码当前无公开销毁静态对象路径，预期其常驻内核运行期；严格的全局生命周期、关机/替换和并发借用契约尚未由类型系统证明。

`vendor/page_table_multiarch/src/bits64.rs:39-44` 的 try_new 分配root，`:61-73` map通过get_entry_mut_or_create沿路径按需申请中间表并写叶项，`:118-126` unmap清叶并返回数据帧、页大小、TLB句柄，本身不释放中间表。`:330-347` 的copy_from只对根表使用 `copy_from_slice`，复制 `[start_idx,end_idx)` 全项，后代页表与其叶映射仍被同一指针引用，没有复制帧或引用计数。`aspace.rs:381-401` 的clone_or_err先创建新root、浅复制kernel项，再建立新用户area；copy后任何Err导致局部new_pt离开作用域。用户数据/area部分失败的完整清理仍需独立验证。

`aspace.rs:442-445` 的AddrSpace Drop先clear所属MemorySet，pt字段随后被Rust析构。`bits64.rs:527-539` 的PageTable64 Drop遍历present且非huge非叶项，调用 `H::dealloc_frame`，最后释放root。`axhal/src/paging.rs:38-47` 将表帧转交物理页分配器。叶数据页由实际MemorySet/backend及映射类型负责，不可把PageTable Drop释放表帧当成叶数据释放。SMP=1不解决两个root对同一中间帧的所有权冲突。

## Sv39 根索引推导

`bits64.rs:8-23` 指定512项，`p3_index(v) = (v >> 30) & 0x1ff`。Sv39以第38位符号扩展，每根项覆盖1 GiB。当前 `configs/riscv64.toml:2-4` 用户空间 `[0x1000,0x4000000000)`，最后地址 `0x3fffffffff`，根索引0至255。当前 `arceos/platforms/riscv64-qemu-virt.toml:23-25` 内核范围 `[0xffffffc000000000,0xfffffffffffff000)`，最后 `0xffffffffffffefff`，根索引256至511。计算方法是 `(base >> 30)&511` 与 `((base+size-1)>>30)&511`。当前用户栈顶 `0x400000000` 的前一字节在索引15。物理内存 `0x80000000` 加direct-map offset `0xffffffc000000000` 得 `0xffffffc080000000`，属于根项258。实验监视的根项由实际kernel base查询得来，不能仅用direct-map示例推断其映射用途。

当前两区在根项级别不重合，但首末区间分别保留4KiB空洞。`copy_from` 扩展到整根项，包括范围之外的槽内地址，必须保证目标root对应整项没有独占内容及将来不会混用。项目配置与当前常规用户创建路径未展示高半区独立用户映射；PageTable64通用 map API和 `copy_mappings_from` 本身不按索引强制禁止，因此不能断言其他配置、其他架构或未来路径不存在高半区私有映射。代码没有全局证明任何根项可永远借用。start/size运算、非canonical地址、跨符号扩展边界、空范围、目标已有项以及共享/独占槽位冲突必须明确拒绝或处理。

## TLB及并发

`page_table_multiarch/src/lib.rs:133-171` 将刷新的责任交给 `TlbFlush`/`TlbFlushAll` 调用方。`arch/riscv.rs:7-12` 使用本地 `sfence_vma` 或 `sfence_vma_all`；`axmm/src/backend/alloc.rs` 解除已映射页时刷页。当前 `copy_from` 不返回刷新句柄，`Drop` 自身也没有对被释放子表做完整同步。安全协议必须先停止在该root上的执行、解除父项、按架构执行所需屏障/TLB失效，确认不存在页面遍历者后才回收；共享非叶项改动需要覆盖所有可能的地址空间。单核也需要处理当前root切换与页表遍历顺序，多核需要远程shootdown和并发生命周期约束。此处是设计要求，并非已验证当前代码实现。

## 三种方案

| 方案 | 数据结构及涉及函数 | 创建、回滚、销毁 | 内存及并发影响 |
| --- | --- | --- | --- |
| A 根项所有权元数据 | `PageTable64` 添加512位borrowed/owned元数据（64字节，实际对齐待测）；修改 try_new、copy_from、Drop、可变map/unmap及axmm两个调用点 | root独占；复制前检查目标无冲突、标记borrowed再写项；失败析构按已标记项跳过共享，私有项递归回收；禁止在借用槽上创建私有子树或实现明确COW/拆分 | 不必动态分配元数据；共享拥有者存活与复制后kernel根项变更传播仍需契约。Drop与地址空间激活/TLB同步仍要设计；仅借用标记不提供共享帧引用计数，SMP需额外锁与shootdown |
| B 内核共享对象及显式引用 | 新建持有共享根/子树的 `KernelMappings`，用户持有其引用；axmm静态对象、PageTable结构和复制入口调整 | 构造前获取对象引用并创建私有root，部分复制的borrowed项在Drop跳过，最后引用消失时唯一拥有者释放；必须避免循环引用和先销毁静态kernel | 可表达生命周期，额外引用/同步开销；分配对象本身OOM需可恢复。仍需定义根项变化传播和SMP刷新的协议 |
| C 表帧级引用计数 | 给物理表帧或父项建立引用元数据，改PagingHandler、各级map/copy/unmap/Drop | 每次共享建立和解除都维护计数，0时释放；部分copy失败逆序减引用，防止双重decrement和ABA；叶数据页单独所有权 | 最灵活，也最复杂。每帧元数据、原子/锁及OOM处理较重，必须覆盖所有PTE更新与巨大页转换；适合未来更广泛共享，SMP需同步和TLB延迟回收 |

**推荐先评估A，并明确以B式的内核长期所有者契约约束借用范围。** 当前固定布局可用少量固定元数据避免页表记录自身的堆分配，但必须先证明每个复制根项的整个槽位都归同一拥有者、借用期间禁止或协调写入、kernel生命周期覆盖所有用户root。不能只根据索引256–511盲目跳过Drop。若需要跨地址空间动态共享、异构槽混合所有权或用户子树共享，则A本身不够，需采用B或C。对外暴露通用copy_from时，不能默认所有调用者都是内核共享借用。

## 资源所有者和事务

| 资源 | 目标唯一责任方或共享协议 | 待证明 |
| --- | --- | --- |
| root页表帧 | 对应 PageTable64 独占 | 不在任何CPU使用后恰好释放一次 |
| 用户私有中间表 | 对应root持有的 owned 子树 | 失败/正常unmap路径不重复释放，借用冲突拒绝 |
| 用户私有数据页 | MemorySet中对应backend/实际分配对象 | 部分area失败、共享页和文件映射需另行定义 |
| 共享内核中间表 | 内核共享对象/内核AddrSpace为拥有者，用户root为借用者 | kernel寿命、root更新及借用释放时序 |
| 内核映射的叶数据页 | 内核物理内存、设备或具体分配的原所有者 | 线性映射不等于物理页所有权，MMIO绝不可按普通数据页释放 |

```mermaid
flowchart TD
  A[创建独占 root] --> B[获得共享所有者的有效借用]
  B --> C[逐项校验目标空闲并登记 borrowed]
  C --> D[复制共享根项]
  D --> E[建立 owned 用户子树和数据区]
  E --> F[完成构造并发布]
  C -->|失败| R[清理已取得的私有资源和借用]
  D -->|失败| R
  E -->|失败| R
  F --> G[停止使用该 root 并完成 TLB 同步]
  G --> H[清理 owned 用户数据与子树]
  H --> I[解除 borrowed 根项并释放 root]
  I --> J[释放借用；共享所有者在最后借用后回收]
```

登记和写PTE的顺序必须保证任一故障点Drop不会将已复制共享项误识为owned。更稳妥的是在同一不可中断/持锁的安全临界区先完成前置校验，再以不可失败的固定元数据原子化发布每一项。当前 `copy_from_slice` 不暴露逐项Err或中途分配，但实验可在诊断副本改为逐项注入以验证未来事务，不应称当前函数可自然返回中途错误。目标项已存在时必须拒绝或通过事务先处理旧owned内容，不能直接覆盖泄漏。

## 最小修改范围与阻塞

候选文件为 `vendor/page_table_multiarch/src/bits64.rs`（结构、复制和Drop）、其 `.cargo-checksum.json`、`arceos/modules/axmm/src/{lib.rs,aspace.rs}`（明确所有者和调用约束）。可能还需 `page_table_multiarch/src/lib.rs` 的接口/错误类型、`axhal/src/paging.rs` 与RISC-V上下文切换接口以表达激活及TLB生命周期。正式清单取决于所有权方案，尚未授权实施。必须保留其他PageTable64架构行为并覆盖x86_64、aarch64调用者，不能把Sv39专用假设无条件放入通用Drop。

阻塞项：kernel共享对象销毁顺序和其他使用者尚未用类型约束；copy_from覆盖非空项/重复复制行为未验证；独立用户高半区与不同平台布局未排除；部分MemorySet映射失败的数据页回滚、借用表项并发修改、TaskExt typed Drop均需另行审查。上次实验尚未检查第二次释放与所有帧账本，因此禁止把本设计标为已修复。

## 测试设计，不在本轮执行

每个场景使用独立源码副本、独立TARGET_DIR和有上限QEMU，锁定输入ELF/镜像/编译参数，保存原始串口、状态及SHA。测试必须同时核对用户任务状态、panic与超时，不能以QEMU 0为通过。

1. 真实kernel owner建立后创建A、B，打印owner/A/B root和至少两层共享表帧、用户表及数据帧；核验对应映射的销毁前基准和访问哨兵。
2. A先销毁，B读取私有用户映射并查询/访问已知存在的内核映射；确认共享表仍为占用、帧账本未释放，B数据不变。B先销毁以独立QEMU反向复测。访问应在有效页表上下文且可安全捕获异常，避免仅query未映射地址。
3. 最后借用者释放后，在允许销毁测试owner的独立合成环境确认共享中间帧每个恰好释放一次；静态全局kernel生产路径无需强行销毁。先声明哪些数据页不由页表拥有。
4. 独立用户root、表帧、数据帧按实际后端所有权逐项记录申请、释放次数，销毁后bitmap与计数一致；测试不可释放同帧两次。
5. copy前、每个根项复制后的中间位置、复制完成后、用户area逐页映射中及构造最终提交前注入失败，逐次独立运行；检查已有共享项、borrowed元数据、父root、现存任务映射和资源账本。
6. 连续100轮创建、执行、销毁，记录独占及共享帧总申请/释放/存活、页分配器空闲及最大连续区，结合堆缓存与引用判定；不能以页数单一指标判断泄漏。
7. 验证借用期间对共享根项/子树进行map、unmap、protect时采用的互斥或拒绝策略，覆盖巨大页和目标槽已有映射、空范围、跨边界和OOM。
8. 针对实际存在的用户/内核哨兵映射建立TLB，切换root并unmap、销毁、复用物理帧后验证不能使用旧翻译；单核先验收，SMP须增加跨核shootdown与并发测试。
9. 回归brk、fork、ELF用户加载、12项进程专项，再按既有方法评估27项basic。失败注入应区分模拟错误和真实分配器耗尽。

## Linux参考与AI记录

Linux v5.15 [kernel/fork.c 的 dup_mm/copy_mm](https://github.com/torvalds/linux/blob/v5.15/kernel/fork.c) 使用 `mmget` 或 `dup_mm`，失败进入 `mmput` 清理；[mm_types.h 的 mm_users/mm_count](https://github.com/torvalds/linux/blob/v5.15/include/linux/mm_types.h) 区分用户和结构体引用；[mm/memory.c 的 free_pgtables/free_pgd_range](https://github.com/torvalds/linux/blob/v5.15/mm/memory.c) 结合mmu_gather处理页表释放；[mm/mmu_gather.c 的 tlb_finish_mmu](https://github.com/torvalds/linux/blob/v5.15/mm/mmu_gather.c) 体现TLB回收顺序。Linux 具体内核映射及页表组织按架构实现，不能直接推定与本项目相同，也未照搬代码。

Codex于本轮辅助源码审查、索引计算与文档整理。未执行测试。人工审核状态待确认，Git提交待填写。

---

## TASK-04D-4B-FOLLOWUP-2A-6 实现前安全审查

2026-12-16，HEAD `35480cc84c3a4bdd9e5ec1f2a1894eb6c4008540`。本节追加保留此前文档及实验结论。本轮只读内核源码、编写设计，未运行QEMU和析构实验。Codex辅助审查，人工审核待确认。此前A/B实验只观察首次错误释放，二次释放及失败注入未实测。

### 所有权修改入口矩阵

依据 `vendor/page_table_multiarch/src/bits64.rs`，PageTable64没有名为 `clear` 的公开方法。`AddrSpace::clear` 在 `arceos/modules/axmm/src/aspace.rs:352-355` 通过MemorySet调用backend unmap，随后 `AddrSpace::Drop:442` 和PageTable64字段析构构成清理链。

| 入口 | 当前修改及风险 | 候选约束 |
| --- | --- | --- |
| `try_new:39` / `alloc_table:353` | 新root清零后返回，当前没有所有权元数据 | 固定元数据在构造返回前全初始化。清零只表示默认独占/非borrowed，不代表表项已经映射 |
| `map:61` | `get_entry_mut_or_create:457` 可沿现有root向下修改或新建中间项，当前无借用检查 | 在取得任何可变子表前，按实际顶层索引拒绝borrowed。包括huge页直达root的情况 |
| `remap:83`、`protect:101`、`unmap:118` | `get_entry_mut:430` 穿过现有root获得叶项，unmap甚至会清理非present项 | 借用槽在访问可变项前统一拒绝。错误时不得清非present条目，亦不得触及后代 |
| `map_region:159`、`unmap_region:228`、`protect_region:268` | 逐页调用前述操作，跨槽时前缀可能已经改变再遇错误 | 对整个范围预检canonical、溢出、页对齐、全部槽位及借用状态，说明后续其他错误是否仍会产生部分操作。不能只逐页检查后称整个调用原子 |
| `next_table_mut_or_create:393`、`get_entry_mut_or_create:457`、`get_entry_mut:430` | 私有方法可取得裸可变表，当前不知道root所有权 | 在统一可变入口守卫顶层槽并审计所有内部调用；不可只在public map加检查而漏remap、unmap、protect |
| `copy_from:330-347` | 直接按整顶层槽覆盖目的root，现有无空槽、借用来源、重复复制和生命周期检查 | 专用借用接口，先检查全部源/目标槽，显式拒绝目标非空或已borrowed，再执行不可分配复制。标记与根项必须在故障点一致 |
| `AddrSpace::clear` / `MemorySet::clear`、backend `unmap` | 间接调用 `unmap`/`unmap_region`。areas中若覆盖借用槽，现有 `clear().unwrap()` 可能panic | 在添加area时就拒绝借用槽并维持MemorySet不变量；析构不能依赖违反不变量时unwrap为唯一处理 |
| `PageTable64::Drop:527`、`walk_recursive:488` | 后序遍历所有非叶present后释放，无借用过滤。现有walk回调不能阻止向borrowed递归 | 新增按顶层槽分派的销毁遍历，**递归前**跳过borrowed，不是仅在post callback跳过释放。避免读取或访问已失效子树 |
| `query:136`、`walk:315` | 只读但会沿共享子树解引用 | 可读以拥有者存活和同步为前提。遍历接口不等于拥有子树；静态 `table_of` 的unsafe生命周期不提供跨对象锁 |
| `root_paddr:48`、`axhal::mem::phys_to_virt` | 暴露物理地址与映射，调用者可通过unsafe原始指针绕开所有权检查 | 公共安全API集中守卫，同时审计unsafe写者及硬件访问。位图本身不能隔离任意裸指针或拥有者侧变化 |

`map`路径中的4级顶层使用p4，3级使用p3；架构通用代码不能把Sv39的p3索引直接用在x86_64/AArch64。查询搜索了工作区内 `.copy_from(`，仅 axmm `aspace.rs:109,388` 是本类型直接调用；公共库下游用户仍可能存在。原始 `copy_from` 的 `start+size-1` 溢出、环绕、目标覆盖和跨顶层项语义需要明确定义，不能仅重命名。

### 借用接口最终建议与状态

推荐拆分普通独占构造路径与**专用内核映射借用接口**，由axmm全局kernel所有者签发不可伪造或受限作用域的借用证明/句柄。避免公共函数接受任意 `Borrowed` 布尔值。当前 `KERNEL_ASPACE: LazyInit<SpinNoIrq<AddrSpace>>` 静态地址和 `kernel_aspace() -> &'static`（`axmm/src/lib.rs:22,60-62,74-80`）是长期存活的实现事实；未找到常规重新初始化、替换或显式销毁路径，**并不构成页表借用的类型化引用或生命周期证明**。需要规定kernel初始化成功后借用、关机或重配置前所有借用者停用、锁顺序及静态owner不能被提前替换。

候选复制事务先验证源确实是受信owner、目标root与所有要复制的顶层槽均空闲、目标slot未borrowed、输入可表示且整槽所有权同质；范围内空root项也必须保留为borrowed或禁止owner后续创建，否则已有用户root不会自动看到新根项。然后在受保护临界区逐项记录borrowed并复制，无动态分配。**对中断、注入和panic**要定义可观察状态：标记先于写入，空但borrowed允许安全析构；写入与标记禁止并发可见的部分状态。复制失败清掉已安装的借用根项并撤销状态，不释放共享子树。可选全量预检后提交无可失败操作，若诊断人为注入中断仍须检查每一中间状态。目标已有owned/borrowed或重复复制默认返回明确冲突，不覆盖或静默替换。若将来需要空borrowed槽转owned，必须先证明拥有者无引用并设计解借用协议，不能仅把bit清零。

`copy_mappings_from` 公开且目前可接受其他 `AddrSpace`，仅检查 `va_range.overlaps`，而 `copy_from` 按**整槽**复制；不同范围不相交并不能证明根槽不重叠。必须按根槽验证目的不存在私有项，也不能将任意来源强制当作永久全局kernel。新接口应将一般copy的语义（深复制或受控共享）分离出来，直至其所有权与寿命可证明时才提供，不能保留未受限浅拷贝成为绕过路径。

### Sv39 当前布局与实际映射

`p3_index=(v>>30)&511`（`bits64.rs:14`），根索引i跨1GiB。用户 `configs/riscv64.toml:2-9` 为 `[0x1000,0x4000000000)`，覆盖0–255；内核配置 `platforms/riscv64-qemu-virt.toml:23-25` 为 `[0xffffffc000000000,0xfffffffffffff000)`，覆盖256–511。每项包含的槽位比配置两端更大，用户首项与内核末项各含未纳入范围的4KiB，不能把它们当成已映射。

`axhal/src/mem.rs:73-75,79-117,123-145` 提供内核镜像各段、free RAM、MMIO；`platform/riscv64_qemu_virt/mem.rs:4-5` 串联free与MMIO；`axmm/src/lib.rs:34-45` 对这些实际region按 `phys_to_virt` 做linear map。平台phys-virt offset为 `0xffffffc000000000`，kernel image base `0xffffffc080200000` 和RAM direct map `0xffffffc080000000` 位于槽258；RTC `0x101000`、PLIC `0x0c000000`、UART/VirtIO `0x10000000`、PCI配置 `0x30000000` 映至槽256，PCI 32-bit MMIO `0x40000000..0x80000000` 落槽257。真实 linker区段末址及启动时区域日志决定具体页范围，不能推断每个槽都present。用户ELF/栈通过 `src/mm.rs:21,39,71` 的用户AddrSpace map_alloc，受 `aspace.rs:165` contains_range 约束，当前合法用户区不进入256–511。没有静态发现当前默认用户MemorySet与内核映射混在同一根槽的路径，非默认调用者、直接PageTable API、其他平台和未来高半区私有映射不受此结论覆盖。

### 活动root、析构与TLB

`axhal/src/arch/riscv/context.rs:269-270` 只设置下次上下文保存的root；`:283-291` 在不同root时调用 `write_page_table_root`。`arch/riscv/mod.rs:61-67` 比较当前satp，改变时写Sv39、ASID 0并执行本地全量 `sfence_vma_all`，相同root时不刷新。`run_queue.rs:84-97` 退出时通知、放入EXITED_TASKS并resched；`:165-188` 切换上下文；`:193-207` GC在task Arc强引用为1时drop。当前 `AxTaskExt::Drop` 不typed析构内部aspace，故不能用现有正常运行的观察反证已建立完整的root释放保证。局部构造失败的 `new_pt` 可不经任务调度而Drop；exec在当前地址空间unmap并显式flush（`src/task.rs:264-280`）。

这些代码支持“正常退出在切走之后GC”的意图，但**尚不能证明所有AddrSpace最后Arc释放场景都发生在其root不再被当前CPU或其他任务使用后**。例如别名Arc、失败分支、手动root使用与GC时序需逐条验证。销毁前要求停止新使用并确认当前satp不指向待释放root；SMP需要全CPU引用/活动集及远程shootdown与完成确认。在解除非叶表项后，须按RISC-V页表更新规则执行适用的内存排序和足够范围的本地sfence，确保没有旧遍历/翻译或远程使用，再释放/复用帧。具体屏障与ASID细节需依据ISA、运行配置和实现审核，不能将“有一次sfence”直接当作全生命周期证明。kernel owner修改已共享子树时，borrowed root仍可能看到修改，必须定义锁和所有使用该映射的CPU刷新；重新安装根项本身不会自动更新已经复制的根项。

### 元数据比较及建议

| 固定结构 | 空间与初始化 | 风险 |
| --- | --- | --- |
| `[u64;8]` 借用位图 | 512位、64字节，不依赖堆；在PageTable64 `try_new`返回前置零；bit=0按现有独占语义，bit=1借用 | 只能表达两态。空borrowed槽必须视作保留，无法表达更复杂shared/refcount；结构体大小/对齐、跨架构表现需编译验证 |
| `[enum;512]` | `repr(u8)`通常512字节，需显式表示Empty/Owned/Borrowed；不依赖堆 | Rust布局必须实际验证，初始化/状态转换更直观但更大，类型化状态仍不能保证owner存活 |
| 两个位图或固定状态机 | 128字节左右，可区分reserved/borrowed/owned | 一致性约束更复杂；若只有一位足够，优先一位加明确定义的root项状态 |

在 `try_new` 申请root成功后、创建可Drop对象时同步初始化元数据；root分配失败不得构造含未初始化metadata的值。位图若放在root外的Rust对象，复制/移动/Drop都需使用同一对象状态，禁止按原始root物理地址构造无元数据别名。对目标初始为空但后来由owner填充的新共享槽，必须选择预建完整顶层项、同步传播或明确冻结该区域，以上均待方案证明。`&mut PageTable64` 只约束同一Rust对象，不能提供对共享物理子树、硬件walker或其他root的全局互斥。

### 最小实现及验收计划

候选改动包括 `vendor/page_table_multiarch/src/bits64.rs` 的固定元数据、受限复制入口、全部可变入口、按顶层槽的Drop；`vendor/page_table_multiarch/src/lib.rs` 的明确冲突/借用错误与API；vendor checksum；`axmm/src/aspace.rs` 和 `axmm/src/lib.rs` 的可信kernel借用入口、MemorySet范围约束；必要时 `axhal`/`axtask` 的root停用与TLB生命周期接口。涉及其它架构的PageTable64默认行为和API兼容需审查。预计是候选文件范围，非已授权修改。

独立测试须覆盖：owned map/drop；borrowed copy/drop不释放；借用槽map、remap、unmap、protect及跨槽region均无部分修改；目标已有项和重复copy拒绝；多槽复制在前、中、后注入失败；owned与borrowed混存和空borrowed槽；切root后销毁；A/B正反销毁与真实存在的内核和用户哨兵访问；在可安全销毁的合成owner中最终共享帧恰好一次释放；100轮及帧/位图账本、真实OOM。每次独立QEMU保存原始日志，确认映射前后及root活动状态，4B之前的全局allocator、Vec记录OOM、unmap中途失败、TLS/namespace错误传播继续作为单独风险。上述均为计划，本轮未执行。

Linux v5.15 的 [copy_mm](https://github.com/torvalds/linux/blob/v5.15/kernel/fork.c) 显式区分mm共享与复制；[mm_types.h](https://github.com/torvalds/linux/blob/v5.15/include/linux/mm_types.h) 区分mm_users与mm_count；[free_pgtables](https://github.com/torvalds/linux/blob/v5.15/mm/memory.c) 和 [tlb_finish_mmu](https://github.com/torvalds/linux/blob/v5.15/mm/mmu_gather.c) 展示页表撤销与延迟回收的关联。它们不能证明当前Rust PageTable64已经有对应引用或shootdown机制，也不应直接移植Linux数据结构。

结论：根项借用位图方向可继续做受控隔离原型，但当前活动root、真正全局所有者寿命、共享槽变化传播、所有copy调用和失败事务等条件尚未证明，不能宣称可安全落地或合入。4B相关记录OOM和回滚中断风险不因本设计而解决。
