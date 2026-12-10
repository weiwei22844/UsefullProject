# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

ElfParse 是一个 MFC 对话框程序（VS 2022 / v143，Unicode，动态链接 MFC，C++20），用于打开 ELF 文件，并在 HexCtrl 十六进制控件中显示 ELF 头，按字段（e_ident、e_type、e_entry……）对 ELF32 / ELF64 头部做彩色高亮。代码注释、对话框资源、界面文本均为简体中文。

## 构建

环境：Visual Studio 2022（v143 工具集）、Windows 10 SDK、MFC 组件、C++20。

只有 **Win32 (x86)** 配置可用。x64 配置缺少 HexCtrl 的包含目录、库依赖和 `stdcpp20` 设置，编译会因找不到 `HexCtrl.h` 直接失败。

```powershell
# 在 VS Developer PowerShell / 开发者命令行中，于仓库根目录执行
msbuild ElfParse.sln /p:Configuration=Debug /p:Platform=x86
msbuild ElfParse.sln /p:Configuration=Release /p:Platform=x86
```

也可以在 VS 中打开 `ElfParse.sln` 选择 `Debug|x86` / `Release|x86` 构建。注意解决方案平台名是 `x86`（映射到项目平台 `Win32`）；若直接构建 `ElfParse\ElfParse.vcxproj`，则用 `/p:Platform=Win32`。

- 输出目录：解决方案根目录 `Debug\`、`Release\`（`ElfParse.exe`、`.pdb`）；中间文件在 `ElfParse\Debug\`、`ElfParse\Release\`。
- 仓库中没有单元测试、lint 配置或 CI。验证改动的方式只有编译 + 手动运行程序打开 ELF 文件。

运行依赖 HexCtrl 动态库：Debug 链接 `HexCtrlx86D.lib` 并加载 `HexCtrlx86D.dll`，Release 链接 `HexCtrlx86.lib` 并加载 `HexCtrlx86.dll`（DLL 均在 `ElfParse\HexCtrl\dll\`）。`ElfParse.vcxproj.user` 只为 `Debug|Win32` 设置了调试器环境变量 `PATH=.\HexCtrl\dll;%PATH%`；直接双击 exe 或在 Release 下调试时，需要把对应 DLL 复制到 exe 旁边，或把该 DLL 目录加入 PATH。MFC 为动态链接，运行时还需要 MFC 运行时库。

## 架构

整体是 VS 的 MFC 对话框应用骨架，业务逻辑几乎全部集中在 `ElfParseDlg.h` / `ElfParseDlg.cpp`：

1. **启动**：`ElfParse.cpp` 中 `CElfParseApp::InitInstance` 以模态方式显示 `CElfParseDlg`（`IDD_ELFPARSE_DIALOG`）。
2. **HexCtrl 集成**：`CElfParseDlg` 持有 `HEXCTRL::IHexCtrlPtr m_myHex`（由 `CreateHexCtrl()` 创建）。`OnInitDialog` 用 `CreateDialogCtrl(IDC_CUSTOM_ELFHEADER, m_hWnd)` 把对话框资源中类名为 `HexCtrl_MainWnd` 的自定义控件占位符实例化为真正的 HexCtrl 控件。
3. **打开文件**：按钮 IDOK（界面文字“打开文件”）总是弹出 `GetOpenFileName`；用 `CreateFile`/`ReadFile` 把整个文件读入 `m_pFileBuf`（`malloc` 分配，重新打开时会 `free` 旧缓冲；分配失败时按 1/10 长度降级并提示）。小于 64 字节的文件被拒绝。
4. **ELF32/ELF64 分派**：根据 `m_pFileBuf[EI_CLASS]`（`ELFCLASS32` / `ELFCLASS64`，常量来自 `ElfParse\elf.h`）选择 `CElfVirtColorsELF32` 或 `CElfVirtColorsELF64` 作为颜色实现，并确定显示长度 `sizeof(Elf32_Ehdr)`（52）或 `sizeof(Elf64_Ehdr)`（64）。
5. **字段着色**：两个 `IHexVirtColors` 实现用 `offsetof(ElfXX_Ehdr, 成员)` 计算每个头字段的字节区间，在 `OnHexGetColor` 中命中区间即设置文字颜色（6 色循环）。
6. **显示**：`SetData(HEXDATA{ ... })`，其中 `spnData` 只有头部字节，`pHexVirtColors` 指向上面的着色器。因此 HexCtrl 视图只显示 ELF 头；文件其余部分虽已读入内存，但不在 HexCtrl 中显示。
7. **字段填充**：打开文件时先校验 ELF magic；小端且类别为 ELF32/ELF64 时，用模板函数 `FillElfHeaderEdits`（`ElfParseDlg.cpp` 匿名命名空间）把 `Elf32_Ehdr`/`Elf64_Ehdr` 各字段以大写十六进制填入对话框预置的 `IDC_EDIT_*` 编辑框（`e_ident` 为 16 字节空格分隔，`EI_CLASS`/`EI_OSABI` 附带符号名，`e_ehsize`～`e_shstrndx` 六个大小/个数/索引字段附带十进制值，如 `0x0034 (52)`）。大端/未知字节序仅警告、不填字段；未知类别仅提示。
8. **Program/Section 表**：小端有效 ELF 时，`BuildProgSectTreeForClass` 在左侧树 `IDC_TREE_PROGSECT` 中按顺序插入 `"N Program Header"` 与 `"N Section: <节名>"`（节名经 `e_shstrndx` 指向的 shstrtab 解析）；`SHT_SYMTAB`/`SHT_DYNSYM` 节只插入一个子节点 `"Symbol 符号表"` 并默认展开该节节点。树节点元数据存放在 `m_vecTreeItems`（`ElfTreeItemInfo`：类型、节索引、项索引）。点击节点触发 `TVN_SELCHANGED`：Program/Section 节点由 `SetupDetailColumns(..., false)` 恢复两列（项目/值），`FillProgSectDetailsForClass` 显示 `Phdr`/`Shdr` 字段；`Symbol 符号表` 节点由 `SetupDetailColumns(..., true)` 切换为六列（序号/名称/值/大小/绑定类型/所属节），`FillSymbolTableForClass` 按 `sh_size / sh_entsize` 为每个符号填充一行（名称经 `sh_link` 字符串表解析）。同时把对应内容送入第二个 HexCtrl `m_SectionDetail`（`IDC_CUSTOM_DETAIL`）：Section 显示 `sh_offset/sh_size` 指向的内容，Program Header 显示 `p_offset/p_filesz` 指向的内容，符号表节点显示整个 `.symtab`/`.dynsym` 内容。按钮 `IDC_BTN_SHOWINFO` 在“字段列表”与“十六进制内容”两种视图间切换：两个控件位置/大小相同且互斥显示，初始显示列表。表项超出已加载范围时只插入可用部分并弹一次警告；不处理扩展编号（PN_XNUM/SHN_XNUM）。

关键文件与外部依赖：

- `ElfParse\elf.h`：vendored 的 BSD-3-Clause ELF ABI 头（`Elf32_Ehdr`、`Elf64_Ehdr`、`EI_CLASS`、`ELFCLASS32/64` 等），不是系统头文件。
- `ElfParse\HexCtrl\`：vendored 的 HexCtrl v3.10（github.com/jovibor/HexCtrl）。`HexCtrl.h` 是单头公共 API（`IHexCtrl`、`IHexTemplates`、`IHexVirtColors`、`HEXDATA`、`HEXCOLORINFO` 等）；`lib\`、`dll\` 是预编译的 Win32 导入库和 DLL。不要修改这些文件；升级时整体替换头文件与二进制。
- `ElfParse\elf32_ehdr.json`：HexCtrl 的“模板（Template）”定义，描述 ELF32 头各字段名/类型，用于模板覆盖层与字段提示。当前未启用：`OnInitDialog` 中相关代码被 `#if 0` 包住，且写死了绝对路径 `D:\work\broadeng\ElfParse\...`；若要启用应改为相对路径或资源路径。
- `ElfParse\ElfParse.rc`：对话框资源（UTF-16LE 编码）。除路径编辑框、HexCtrl 占位控件和 `IDC_EDIT_e_*`/`IDC_EDIT_EI_*` 字段编辑框外，还有左侧树 `IDC_TREE_PROGSECT`（`m_TreeProgSect`，样式含 `TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS`）、右侧报表列表 `IDC_LIST_PROSEC`（`m_ListProSec`，“项目/值”两列）、详情 HexCtrl `IDC_CUSTOM_DETAIL`（`m_SectionDetail`，运行时重定位到列表区域）和切换按钮 `IDC_BTN_SHOWINFO`。

## 修改时注意

- 所有 `.cpp` 必须在最前面 `#include "pch.h"`（所有配置都启用了预编译头）。新增源文件要在 `ElfParse.vcxproj`（以及 `ElfParse.vcxproj.filters`）中显式添加——项目没有源文件通配。
- HexCtrl 头要求 C++20（`std::span`、`std::byte` 等），语言标准不足时 `HexCtrl.h` 会 `#error`。若新建或修改项目配置，不要漏掉 `LanguageStandard=stdcpp20`、`HexCtrl` 包含目录以及对应的导入库。
- `m_pFileBuf` 在 `OnBnClickedOk` 中 `malloc`/重新分配，但没有在对话框销毁时释放；`m_BufLen` 只记录分配的缓冲区长度。改动文件加载逻辑时维持这一生命周期或顺手修复。
- 界面文本与注释统一使用简体中文，与现有代码保持一致。
