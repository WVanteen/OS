# 共享页表所有权实现前安全审查

2026-12-16，TASK-04D-4B-FOLLOWUP-2A-6。实际开始 HEAD `1f9cdb2e6b7a234fd7f196de3ff5f3d76dbaa87a`，工作区及暂存区干净。较任务所列 `35480cc84c3a4bdd9e5ec1f2a1894eb6c4008540` 更新，HEAD主题为“补充共享页表所有权设计分析”。实际已有设计文档 SHA-256 `40f5dd6b182cc77f74222771c64ffac93504077aa4ce5a4720a586adb62bec6b`，与任务所给历史摘要 `e91463f621eb4c6bd39df7c2b94a98dfd2921b87372faba540afe009aeae14a4` 不同。此前文档已被追加过一轮实现前分析并提交；本报告独立保留，不覆盖它。源码路径以 `src/starry-next/` 为根。

## 一、结论与证据等级

**结论：尚不满足安全实现的全部前置证明，不能建议把A作为通用 PageTable64 所有权方案。** 可考虑在明确授权的隔离实验中实现受限单核Sv39原型，但这不是准许合入4B或认定生产可用。关键未证明项为kernel owner的类型化寿命、共享槽后续变更传播、所有root被停用后回收、同一槽混合所有权及其他架构影响。

既有真实实验的 A先销毁/B先销毁各观察一次共享中间表释放，详情见 [设计报告](SHARED_PAGE_TABLE_DESIGN.md) 的历史记录及被忽略的 `build/task-04d-4b-followup-2a-4/SHARED_PAGE_TABLE_OWNERSHIP.md`。尚未实测第二次销毁、双重释放、构造中途失败及最终泄漏。本轮不重新运行实验。

## 二、实际生命周期与全部静态调用点

1. `arceos/modules/axmm/src/lib.rs:34-45` 创建kernel AddrSpace，从 `axhal/src/mem.rs:73-75,79-145` 收集内核镜像段、空闲RAM和MMIO，使用 `map_linear` 建立映射。`lib.rs:74-80` 将其放入全局静态 `KERNEL_ASPACE: LazyInit<SpinNoIrq<AddrSpace>>` 并设置root。
2. `src/mm.rs:21` -> `axmm/src/lib.rs:50-55 new_user_aspace` -> `aspace.rs:57-64 new_empty` -> `PageTable64::try_new`（`vendor/page_table_multiarch/src/bits64.rs:39`）分配、清零独立root；再经 `aspace.rs:105-109 copy_mappings_from` 把kernel范围浅拷入用户root。
3. `src/task.rs:89` -> `aspace.rs:381-421 clone_or_err` 新建root，先从kernel复制范围，再创建用户area并复制内容。kernel copy以后如后续返回Err，局部 `new_pt` 被析构，走现有Drop。
4. 全仓库 `.copy_from(` 搜索所得 PageTable64 直接调用**仅两处**，`aspace.rs:109` 和 `:388`；其他命中为注释或virtio指针方法。`copy_mappings_from` 为public，外部依赖调用不能靠仓库搜索排除。`:109` 接收任意AddrSpace并只检查虚拟范围overlap，不能证明根槽独占或来源为全局kernel。
5. `bits64.rs:61,83,101,118,159,228,268,393,430,457` 覆盖 map/remap/protect/unmap、三种逐页region和中间项创建/可变查找；unmap可清除非present项。`copy_from:330-347` 使用根表 `copy_from_slice`，允许按地址范围扩展到首尾整项，并没有目标非空、重复复制或借用来源校验。`start+size-1` 需处理溢出和跨canonical半区；size=0直接返回。
6. `aspace.rs:442` Drop先clear MemorySet，然后 `PageTable64::Drop`（`bits64.rs:527-539`）递归非叶present项，逐帧dealloc，再释放root；此逻辑没有拥有/借用状态。普通unmap `bits64.rs:118` 清叶并返回frame/TLB句柄，并不回收中间表。

所有权图是目标模型，不表示已有代码已具备：

```text
KERNEL_ASPACE ──拥有──> kernel中间表子树 ──映射──> RAM/MMIO等叶目标
       │                  ↑
       ├─借用许可─> user A root(独占) ─borrowed根项─┤
       └─借用许可─> user B root(独占) ─borrowed根项─┘
                       └─owned根项→ 私有用户中间表 → 用户数据页
```

内核线性映射/MMIO目标不因PTE存在而成为PageTable所有的物理数据页。用户匿名数据页通常由MemorySet/backend负责；文件映射可能需要其他对象、共享和写回协议，当前尚未证明完整。root帧应归每个PageTable64独占，借用标记只能控制其子树，不可把root本身标为共享。

## 三、Sv39范围与限制

依据 `configs/riscv64.toml:2-9`、`arceos/platforms/riscv64-qemu-virt.toml:9-25`、`bits64.rs:8-15`，p3索引 `(v >> 30) & 511`，每槽1GiB。用户 `[0x1000,0x4000000000)` 覆盖索引0–255；kernel `[0xffffffc000000000,0xfffffffffffff000)` 覆盖256–511。Sv39低/高canonical区间由第38位符号扩展，中间非canonical区不可作为连续范围跨越。用户和kernel当前根槽不重合，但配置范围首末各留下槽内空洞，浅copy仍复制整个槽。

当前映射依据 `axhal/src/mem.rs:73-145` 和 `axhal/src/platform/riscv64_qemu_virt/mem.rs:4`，kernel镜像、RAM直映、MMIO由memory_regions提供并由map_linear逐区域建立。kernel vaddr `0xffffffc080200000` 和RAM direct map `0xffffffc080000000` 位于258；RTC/PLIC/UART/VirtIO/PCI配置映射位于256，32位PCI MMIO位于257。实际链接区末端与具体present项依赖构建/启动。当前src/mm用户area受 `aspace.rs:165` 地址空间范围检查，未发现默认用户私有area和kernel处于同一根槽；公共PageTable直接接口、任意AddrSpace、其他平台及未来高地址映射不受此证明覆盖。**借用整个槽内只有同一owner的前提尚未由类型/API强制，不能推广到其他配置或架构。**

## 四、借用修改及接口策略

优先设计A的受限版本，结合B式长期kernel所有者许可。推荐将现有无约束 `copy_from` 分离成专用 `borrow_kernel_roots` 和未来明确语义的独占深复制/共享接口。专用API只能由axmm持有已初始化kernel owner的受限引用或不可伪造许可调用，不能对任意临时页表接收 `borrowed=true`。类型、锁和寿命需要具体设计，目前静态 `LazyInit` 的 `'static` 访问与无显式销毁路径支持常驻意图，但不能单凭它证明页表子树永不被修改、替换或释放。

调用前对整个范围检查：合法canonical半区、checked加法、对齐与半开区间、无符号扩展跨界、目标覆盖的完整根槽均空且未reserved/borrowed、来源整槽属于同一owner、目标和来源不构成非法别名。零长度约定为空操作且无状态变化；重复借用和目标已存在项明确返回冲突，不覆盖；非整槽输入应在可信调用者证明槽内所有权时才允许，或直接拒绝。现有kernel配置并非末端整槽对齐，具体API可接收显式可信槽索引范围并验证被扩大部分无独占内容，不能仅要求配置自然整槽对齐而忽略现有场景。

目标每槽的borrowed状态必须在共享PTE被写入前有效，且更新中禁止其他观察者看到不一致。全部检查及固定内存准备先完成；若诊断中途失败，逆序清除本次已安装借用根项及状态，绝不dealloc共享表。对空来源槽也需保留借用/预留状态，以阻止用户在之后创建独占映射。源owner之后如果创建此前为空的根项，原来的浅拷贝不会自动更新；必须在借用期间冻结根项、预先建立并固定共享根项，或提供同步广播与TLB方案。这三者尚未选择或证明。

借用者对borrowed槽的 `map`、`remap`、`unmap`、`protect` 和相应region操作均应在任何页表或MemorySet修改前返回明确错误；跨槽操作预检所有槽，避免前缀已经修改。禁止在借用槽下创建私有用户子树。get_entry_mut及get_entry_mut_or_create是共享的内部守卫位置，还需逐项审计绕过路径和裸物理指针。内核拥有者修改子树则需要单独的锁、可见性和TLB协议，借用者不能擅自绕过。

## 五、方案比较

| 方案 | 优点 | 尚需解决的问题 |
| --- | --- | --- |
| A 根项Owned/Borrowed固定标记 | `[u64;8]` 512bit=64字节，无普通堆分配。try_new在对象可Drop前全零初始化，成功复制前建立借用元数据；Drop在**递归前**跳过borrowed槽，root仍独占 | 仅能区分根槽，不证明owner寿命、共享子树修改同步，也无法表示同槽混合或动态用户子树共享。`&mut`约束单个Rust对象，不能保护不同root共享的物理页或裸指针 |
| B 独立KernelMappings对象/引用 | 可显式携带长期所有者和同步协议；每个用户root持有引用，退出借用后才允许owner释放 | 需新增对象或受控静态引用、明确初始化和错误策略、解决引用循环、root项变化传播及多核TLB；如果使用Arc/Vec普通堆分配须处理真实OOM |
| C 表帧引用计数 | 支持一般动态共享及子树嵌套 | 所有PTE安装/移除、huge页转换、失败清理、ABA及并发都要维护元数据和引用；内存及复杂度最高，不直接处理叶数据页所有权 |

在当前受限Sv39 kernel全局常驻、根槽同质且借用期不可任意变更的前提可用A；对公共、任意所有者、动态用户共享的通用接口，A不独立满足寿命要求，应采用B或C提供真正所有权。尚无完整证据使这些前提自动成立，故不能选择A即宣布通用安全。无动态所有权元数据不代表page table frame、area、数据页的申请没有OOM。

## 六、释放、活动root和TLB

`axhal/src/arch/riscv/context.rs:269-286` 保存任务root并在不同root任务切换时调用 `arch/riscv/mod.rs:61-67`，后者写 `satp`、ASID 0，并执行本地 `sfence_vma_all`；同root不刷。`axtask/src/run_queue.rs:84-97,165-207` 的退出路径通知、排入退出队列、重新调度，GC依据task Arc计数最后释放，体现先切换再GC的意图，但不是所有地址空间Arc最后引用和局部构造失败的证明。`AddrSpace::drop`、`PageTable64::drop` 均没有活动root检查。TaskExt目前无typed析构，泄漏掩盖的路径不能当成安全保证。

单核目标需要保证root未在CPU执行、不能再被切入、对应父PTE清除和必要本地内存顺序/`sfence.vma` 完成后再回收页表帧；是否需要对非活动root在切换时刷全、如何处理当前root或未完成walker必须依据RISC-V ISA与实现单独证明。借用项不释放共享子表；owner修改借用子树时，需确保所有地址空间见到更改并对影响的翻译执行适当刷新。`TlbFlush`/`TlbFlushAll` 由调用者选择flush或ignore（`page_table_multiarch/src/lib.rs:133-171`），不能单凭对象存在视为已经flush。多核需要活动CPU追踪、跨核shootdown、确认和并发读侧/释放屏障，**当前未实现或未验证，不在单核原型验收中声称支持**。必要时必须修改 `axhal`/上下文和axtask接口，当前不能证明无需改动。

## 七、15项实现前问题

| # | 结论 |
| --- | --- |
| 1 | 用户A/B各自 `new_user_aspace -> copy_mappings_from -> copy_from` 从同一个kernel root浅复制 |
| 2 | PageTable64源码直接调用两个，`aspace.rs:109,388`。public API下游未知 |
| 3 | 当前配置0–255/256–511有公式、配置和实际map路径依据，完整槽所有权和通用配置尚未证明 |
| 4 | 现状没有阻止，候选所有可变入口和整range预检拒绝borrowed；unsafe物理写仍需审计 |
| 5 | 当前无保证；候选复制前预检，标记先于PTE写、确保临界区一致，失败仅撤销本次borrowed根项 |
| 6 | 当前Drop递归全部，候选只递归owned并单独维护MemorySet叶数据；需帧账本测试 |
| 7 | 静态LazyInit说明当前意图长期存在，类型/锁/生命周期未证明；受限owner引用和停用顺序为阻塞 |
| 8 | 非空目标拒绝；替换需另设计可回滚事务 |
| 9 | 默认明确冲突，不能静默覆盖 |
| 10 | 空范围no-op；checked范围、canonical和槽边界全部预检，非法/跨半区拒绝 |
| 11 | 是，现有Drop可实测误释放共享中间表，必须在递归前区分 |
| 12 | 禁止root继续使用，完成PTE更新、适用顺序屏障和本地sfence；SMP需远程shootdown确认再复用 |
| 13 | 可能需要修改axhal/axtask，当前活动root证明不足，不能确定无需修改 |
| 14 | PageTable64也用于Sv48、x86_64、AArch64，通用修改影响其编译和语义；LoongArch尚无目标支持证据 |
| 15 | 元数据内嵌固定 `[u64;8]`，try_new构造时初始化；无Vec分配，但root页、上下文及其他资源OOM仍需处理 |

## 八、隔离实现顺序与测试设计

前置源码范围：`vendor/page_table_multiarch/src/bits64.rs` 结构、入口及Drop，可能 `src/lib.rs` 错误与接口及vendor checksum；`arceos/modules/axmm/src/aspace.rs`、`lib.rs` 提供受信owner与slot验证；是否修改 `axhal/src/arch/riscv/{context.rs,mod.rs}` 或 `axtask` 取决于活动root协议审查。不能把上述候选清单视为已经完成或已授权主树修改。

实施顺序：先独立证明owner寿命、共享槽不可混用/更新传播、root停用/屏障，再设计受限借用能力与固定元数据，随后实现预检与按槽Drop，最后在隔离构建进行验证。若这些不变量不能证明，应改用B或C，暂缓A的落地。每项保留原始串口、分配来源及每帧地址/次数、独立TARGET_DIR、SHA、超时与用户任务退出状态。

| 测试 | 预期及计数 |
| --- | --- |
| A/B建立共享 | 两root不同，共享各级帧地址一致；记录root/子表/叶数据分类和allocator位图计数 |
| A先销毁、B先销毁 | 各独立运行，幸存者访问已知有效kernel和用户哨兵。借用者销毁共享帧释放数0，owned root/表帧按账本各释放1 |
| 最终owner | 在可安全销毁的独立合成owner场景最后借用退出后，每个共享表帧释放恰好1；生产静态owner不擅自析构 |
| 根项复制前、中、后注入 | 未安装槽不变，已借用槽仅撤销根项/标记，共享帧释放0，私有帧各释放1；记录空闲页及位图一致 |
| 目标非空/重复copy/非法范围 | 返回冲突或参数错误，PTE、标记、所有owner映射与计数不变；空范围为no-op |
| 借用项map/remap/unmap/protect和跨槽region | 返回拒绝且不得修改PTE/MemorySet前缀、帧及计数 |
| 用户私有页销毁 | 私有root、表及实际数据所有权逐帧核对，数据和页表分别计数，禁止重复释放 |
| 100轮及内存账本 | 记录页表申请/释放/存活、物理空闲和最大连续区、缓存与引用；不能只凭空闲总数判断泄漏 |
| root切换/TLB和物理复用 | 已知有效哨兵先填充TLB，再停用旧root、刷新及复用；确保旧映射不可见、活跃借用者有效 |
| bbound→bfork及ELF/栈回归 | 相同QEMU顺序、用户各自 Some(0)、无panic/timeout，原始串口和状态均保留；该测试不替代4B边界故障注入 |

## 九、参考与独立限制

Linux v5.15 [`kernel/fork.c` 的 dup_mm/copy_mm](https://github.com/torvalds/linux/blob/v5.15/kernel/fork.c) 使用 `mmget`/`dup_mm` 及失败后的 `mmput`；[`include/linux/mm_types.h` 的 mm_users/mm_count](https://github.com/torvalds/linux/blob/v5.15/include/linux/mm_types.h) 区分使用者和结构体引用；[`mm/memory.c` 的 free_pgtables](https://github.com/torvalds/linux/blob/v5.15/mm/memory.c) 与 [`mm/mmu_gather.c` 的 tlb_finish_mmu](https://github.com/torvalds/linux/blob/v5.15/mm/mmu_gather.c) 展示撤销及延迟回收；[`kernel/exit.c`](https://github.com/torvalds/linux/blob/v5.15/kernel/exit.c) 提供退出生命周期参考。只借鉴分层引用、发布与回收顺序，不声称Starry-next已实现Linux机制。

4B记录Vec真实OOM、全局分配器失败传播、TLS/命名空间错误传播、TaskExt类型化析构和回滚中途unmap失败仍分别未解决。不得因本报告判定4B可合入。本轮未执行QEMU、未修改源码/旧文档/旧补丁；Codex辅助审查与写作，人工审核待确认。
