# ELF 头字段解析与对话框填充 —— 设计

- 日期：2026-12-09
- 状态：已批准
- 涉及文件：`ElfParse/ElfParseDlg.cpp`（仅此一个）

## 目标

打开 ELF 文件后，按 `Elf32_Ehdr` / `Elf64_Ehdr` 解析 ELF 头，把字段值填充到 `IDD_ELFPARSE_DIALOG` 中已预置、但代码从未使用的 16 个 `IDC_EDIT_*` 编辑框。

## 范围

- 同时支持 ELF32 与 ELF64（两种头结构字段名一致，用模板复用）。
- 所有字段值以大写十六进制显示。
- 大端 ELF（`EI_DATA != ELFDATA2LSB`）：弹窗提示，不填充字段，仍显示十六进制视图。
- 不新增控件、不修改对话框布局、不改动 `HexCtrl/` 与 `elf.h`。

## 实现设计

### 辅助函数（`ElfParseDlg.cpp` 顶部匿名命名空间）

| 函数 | 职责 |
|---|---|
| `template<class T> CString FormatHex(T v)` | 输出 `0x%0*llX`，补零位宽 = `sizeof(T)*2` |
| `CString FormatElfClass(unsigned char)` | `01 (ELF32)` / `02 (ELF64)` / `XX (Unknown)` |
| `CString FormatElfOsAbi(unsigned char)` | `03 (LINUX)` 等，符号名取自 `elf.h` 的 `ELFOSABI_*`；未知值显示 `(Unknown)` |
| `void ClearElfHeaderEdits(CWnd*)` | 清空全部 16 个字段编辑框 |
| `template<class TEhdr> void FillElfHeaderEdits(CWnd*, const TEhdr&)` | 填充全部字段；`TEhdr` 为 `Elf32_Ehdr` 或 `Elf64_Ehdr` |

### `OnBnClickedOk` 流程（文件读取成功后）

1. `ClearElfHeaderEdits(this)`；
2. 校验 `EI_MAG0..EI_MAG3`；不是 ELF → 错误提示并返回，不更新视图；
3. 读取 `EI_DATA`；非小端 → 警告“暂不支持大端或未知字节序，仅显示十六进制内容”；
4. 按 `EI_CLASS` 分派：
   - `ELFCLASS32`：绑定 32 位着色器，小端时 `FillElfHeaderEdits(*reinterpret_cast<const Elf32_Ehdr*>(m_pFileBuf))`；
   - `ELFCLASS64`：绑定 64 位着色器，小端时同理用 `Elf64_Ehdr`；
   - 其他：错误提示“未知的 ELF 文件类别”，不绑定着色器；
5. `SetData` 显示（保持现有 `renderSz` 逻辑）。

### 字段映射

| 控件 | 内容 |
|---|---|
| `IDC_EDIT_e_ident` | `EI_NIDENT`（16）字节大写十六进制，空格分隔，如 `7F 45 4C 46 01 01 01 00 ...` |
| `IDC_EDIT_EI_CLASS` | `%02X (符号名)` |
| `IDC_EDIT_EI_OSABI` | `%02X (符号名)` |
| `IDC_EDIT_e_type` … `IDC_EDIT_e_shstrndx` | `0x` + 按字段类型宽度补零的大写十六进制 |

## 错误处理

- 非法 magic：`MessageBox` 错误 + `return`（不刷新 HexCtrl 视图）。
- 大端/未知字节序：`MessageBox` 警告，继续 `SetData`。
- 未知 ELF class：`MessageBox` 错误，仅显示前 64 字节（`renderSz` 保持缺省）。
- 文件大小检查沿用现有逻辑（小于 64 字节拒绝）。

## 验证

- `msbuild ElfParse.sln /p:Configuration=Debug /p:Platform=x86` 编译通过。
- 手动打开 32 位、64 位 ELF 各一个，逐项核对 16 个字段与 HexCtrl 视图一致。
- 非 ELF 文件、大端 ELF 各验证一次提示行为。

## 说明

- 仓库不是 git 仓库，设计文档无法 commit。
- 项目无测试框架，验证以编译 + 手动运行核对为主。
