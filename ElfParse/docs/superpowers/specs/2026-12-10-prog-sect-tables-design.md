# Program/Section Header 表解析与树/列表展示 —— 设计

- 日期：2026-12-10
- 状态：已批准
- 涉及文件：`ElfParse/ElfParseDlg.h`、`ElfParse/ElfParseDlg.cpp`（不新增控件、不改 .rc）

## 目标

打开 ELF 文件后解析 Program header table 与 Section header table，在左侧树 `IDC_TREE_PROGSECT` 中按顺序列出条目；点击条目时，在右侧列表 `IDC_LIST_PROSEC` 中以“项目 / 值”两列显示对应结构体字段（中文含义）及值。

## 方案

打开文件时读取整个文件；建树时解析表项与节名；点击条目时按需解析该结构体并填充右侧列表。不预先缓存全部字段字符串。

## 详细设计

### 文件读取

- `ReadFile` 由只读前 `sizeof(Elf64_Ehdr)`（64）字节改为读取 `m_BufLen`（整个文件；分配失败时沿用现有 1/10 降级长度），并校验实际读取字节数。
- 仅在小端（`ELFDATA2LSB`）且类别为 ELF32/ELF64 时建树；大端/未知类别沿用现有提示，树与右侧列表保持为空。
- 每次打开文件先清空头部编辑框、树、右侧列表。

### 左侧树（`IDC_TREE_PROGSECT` / `m_TreeProgSect`）

- 先插入 `e_phnum` 项 `"N Program Header"`，再插入 `e_shnum` 项 `"N Section: <节名>"`。
- 节名通过 `e_shstrndx` 指向的节头（shstrtab）的 `sh_offset`/`sh_size` 解析；空名显示 `(无名称)`，越界或无效索引显示 `(未知)`。
- 每个节点用 `SetItemData` 记录 `(索引 << 1) | 是否 Section`。
- 表项步长使用 `e_phentsize` / `e_shentsize`；表项必须完整落在 `m_BufLen` 内才插入；截断或步长小于结构体大小时返回警告标志，由调用方提示一次。
- 新增 `TVN_SELCHANGED` 消息处理：取节点数据，按 32/64 位分派填充右侧列表。

### 右侧列表（`IDC_LIST_PROSEC` / `m_ListProSec`）

- 列：`项目`、`值`；列宽调整为 160 / 300；扩展样式 `LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES`。
- Program Header 按结构体顺序显示（32 位与 64 位字段顺序不同）：
  - `p_type（段类型）`、`p_offset（文件中的偏移）`、`p_vaddr（虚拟地址）`、`p_paddr（物理地址）`、`p_filesz（文件中的大小）`、`p_memsz（内存中的大小）`、`p_flags（段标志）`、`p_align（对齐）`
- Section Header 显示：
  - `sh_name（节名称）`、`sh_type（节类型）`、`sh_flags（节标志）`、`sh_addr（虚拟地址）`、`sh_offset（文件中的偏移）`、`sh_size（节大小）`、`sh_link（关联节索引）`、`sh_info（附加信息）`、`sh_addralign（地址对齐）`、`sh_entsize（表项大小）`
- 值格式：
  - 枚举值附符号名：`0x00000001 (PT_LOAD)`、`0x00000001 (SHT_PROGBITS)`；`sh_name` 附节名：`0x0000000B (.text)`
  - 段标志：`0x00000005 (R|X)`（`PF_R`/`PF_W`/`PF_X` 组合，无标志时 `(无)`）
  - 地址/偏移纯十六进制；大小/对齐/索引类附十进制：`0x00000034 (52)`
  - 未知枚举值只显示十六进制
- 每次点击先清空再填充。

### 容错

- 表项越界、`e_phentsize`/`e_shentsize` 过小、节名越界均不崩溃：跳过或显示占位文本。
- 不处理扩展编号（`e_phnum = PN_XNUM`、`e_shnum = 0` 时实际数量存于 section 0 的情况）。
- `m_pFileBuf == nullptr` 或非小端时，点击树节点不填充。

## 验证

- Debug/Release x86 构建通过。
- 构造含 2 个 program header、3 个 section（含 shstrtab 与 .text）的 32/64 位 ELF 测试文件，验证：
  - 树条目文本与数量、节名解析；
  - 点击 program header / section 条目后右侧两列字段与值；
  - 非 ELF、大端、截断文件的行为。
- 项目无测试框架，采用临时 UI 自动化/截图验证，测试文件不留在仓库。
