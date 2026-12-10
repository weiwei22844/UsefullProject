
// ElfParseDlg.h: 头文件
//

#pragma once
#include <vector>
#include "HexCtrl.h"
#include "elf.h"

using namespace HEXCTRL;

enum class ElfTreeItemKind
{
	ProgramHeader,
	Section,
	SymbolTable
};

struct ElfTreeItemInfo
{
	ElfTreeItemKind eKind = ElfTreeItemKind::ProgramHeader;
	unsigned int uSection = 0; // Symbol 所属节索引
	unsigned int uIndex = 0;   // 表项/符号索引
};

// 实现虚拟着色接口Elf32_Ehdr上色
class CElfVirtColorsELF32 : public IHexVirtColors
{
public:
	virtual bool OnHexGetColor(HEXCOLORINFO& ci) override
	{
        // 各个成员偏移
        const ULONGLONG off_e_ident = offsetof(Elf32_Ehdr, e_ident);
        const ULONGLONG off_e_type = offsetof(Elf32_Ehdr, e_type);
        const ULONGLONG off_e_machine = offsetof(Elf32_Ehdr, e_machine);
        const ULONGLONG off_e_version = offsetof(Elf32_Ehdr, e_version);
        const ULONGLONG off_e_entry = offsetof(Elf32_Ehdr, e_entry);
        const ULONGLONG off_e_phoff = offsetof(Elf32_Ehdr, e_phoff);
        const ULONGLONG off_e_shoff = offsetof(Elf32_Ehdr, e_shoff);
        const ULONGLONG off_e_flags = offsetof(Elf32_Ehdr, e_flags);
        const ULONGLONG off_e_ehsize = offsetof(Elf32_Ehdr, e_ehsize);
        const ULONGLONG off_e_phentsize = offsetof(Elf32_Ehdr, e_phentsize);
        const ULONGLONG off_e_phnum = offsetof(Elf32_Ehdr, e_phnum);
        const ULONGLONG off_e_shentsize = offsetof(Elf32_Ehdr, e_shentsize);
        const ULONGLONG off_e_shnum = offsetof(Elf32_Ehdr, e_shnum);
        const ULONGLONG off_e_shstrndx = offsetof(Elf32_Ehdr, e_shstrndx);
        const ULONGLONG ehdr_len = sizeof(Elf32_Ehdr);

        // 颜色循环表
        COLORREF colors[] = {
            RGB(0xA0, 0, 0),
            RGB(0, 0xA0, 0),
            RGB(0, 0, 0xA0),
            RGB(0xA0, 0xA0, 0),
            RGB(0xA0, 0, 0xA0),
            RGB(0, 0xA0, 0xA0)
        };
        int colorCount = sizeof(colors) / sizeof(COLORREF);

        // 区间表：开始、结束、颜色下标
        struct Range
        {
            ULONGLONG beg;
            ULONGLONG end;
            int idx;
        } ranges[] =
        {
            { off_e_ident,     off_e_type,      0 },
            { off_e_type,      off_e_machine,   1 },
            { off_e_machine,   off_e_version,   2 },
            { off_e_version,   off_e_entry,     3 },
            { off_e_entry,     off_e_phoff,     4 },
            { off_e_phoff,     off_e_shoff,     5 },
            { off_e_shoff,     off_e_flags,     0 },
            { off_e_flags,     off_e_ehsize,    1 },
            { off_e_ehsize,    off_e_phentsize, 2 },
            { off_e_phentsize, off_e_phnum,     3 },
            { off_e_phnum,     off_e_shentsize, 4 },
            { off_e_shentsize, off_e_shnum,     5 },
            { off_e_shnum,     off_e_shstrndx,  0 },
            { off_e_shstrndx,  ehdr_len,        1 }
        };
        int rangeCount = sizeof(ranges) / sizeof(Range);

        for (int i = 0; i < rangeCount; ++i)
        {
            Range& r = ranges[i];
            if (ci.ullOffset >= r.beg && ci.ullOffset < r.end)
            {
#if 0
                ci.stClr.clrBk = colors[r.idx % colorCount];
                ci.stClr.clrText = RGB(0xFF, 0xFF, 0xFF);
#else
                ci.stClr.clrText = colors[r.idx % colorCount];
#endif
                return true;
            }
        }
        return false;
	}
};

class CElfVirtColorsELF64 : public IHexVirtColors
{
public:
    virtual bool OnHexGetColor(HEXCOLORINFO& ci) override
    {
        const ULONGLONG off_e_ident = offsetof(Elf64_Ehdr, e_ident);
        const ULONGLONG off_e_type = offsetof(Elf64_Ehdr, e_type);
        const ULONGLONG off_e_machine = offsetof(Elf64_Ehdr, e_machine);
        const ULONGLONG off_e_version = offsetof(Elf64_Ehdr, e_version);
        const ULONGLONG off_e_entry = offsetof(Elf64_Ehdr, e_entry);
        const ULONGLONG off_e_phoff = offsetof(Elf64_Ehdr, e_phoff);
        const ULONGLONG off_e_shoff = offsetof(Elf64_Ehdr, e_shoff);
        const ULONGLONG off_e_flags = offsetof(Elf64_Ehdr, e_flags);
        const ULONGLONG off_e_ehsize = offsetof(Elf64_Ehdr, e_ehsize);
        const ULONGLONG off_e_phentsize = offsetof(Elf64_Ehdr, e_phentsize);
        const ULONGLONG off_e_phnum = offsetof(Elf64_Ehdr, e_phnum);
        const ULONGLONG off_e_shentsize = offsetof(Elf64_Ehdr, e_shentsize);
        const ULONGLONG off_e_shnum = offsetof(Elf64_Ehdr, e_shnum);
        const ULONGLONG off_e_shstrndx = offsetof(Elf64_Ehdr, e_shstrndx);
        const ULONGLONG ehdr_len = sizeof(Elf64_Ehdr);

        COLORREF colors[] = {
            RGB(0xA0, 0, 0),
            RGB(0, 0xA0, 0),
            RGB(0, 0, 0xA0),
            RGB(0xA0, 0xA0, 0),
            RGB(0xA0, 0, 0xA0),
            RGB(0, 0xA0, 0xA0)
        };
        int colorCount = sizeof(colors) / sizeof(COLORREF);

        struct Range
        {
            ULONGLONG beg;
            ULONGLONG end;
            int idx;
        } ranges[] =
        {
            { off_e_ident,     off_e_type,      0 },
            { off_e_type,      off_e_machine,   1 },
            { off_e_machine,   off_e_version,   2 },
            { off_e_version,   off_e_entry,     3 },
            { off_e_entry,     off_e_phoff,     4 },
            { off_e_phoff,     off_e_shoff,     5 },
            { off_e_shoff,     off_e_flags,     0 },
            { off_e_flags,     off_e_ehsize,    1 },
            { off_e_ehsize,    off_e_phentsize, 2 },
            { off_e_phentsize, off_e_phnum,     3 },
            { off_e_phnum,     off_e_shentsize, 4 },
            { off_e_shentsize, off_e_shnum,     5 },
            { off_e_shnum,     off_e_shstrndx,  0 },
            { off_e_shstrndx,  ehdr_len,        1 }
        };
        int rangeCount = sizeof(ranges) / sizeof(Range);
        for (int i = 0; i < rangeCount; ++i)
        {
            Range& r = ranges[i];
            if (ci.ullOffset >= r.beg && ci.ullOffset < r.end)
            {
#if 0
                ci.stClr.clrBk = colors[r.idx % colorCount];
                ci.stClr.clrText = RGB(0xFF, 0xFF, 0xFF);
#else
                ci.stClr.clrText = colors[r.idx % colorCount];
#endif
                return true;
            }
        }
        return false;
    }
};


// CElfParseDlg 对话框
class CElfParseDlg : public CDialogEx
{
// 构造
public:
	CElfParseDlg(CWnd* pParent = nullptr);	// 标准构造函数

    unsigned char *m_pFileBuf;
    unsigned int m_BufLen;
    BOOL m_bShowDetail;
    std::vector<ElfTreeItemInfo> m_vecTreeItems;
	std::unique_ptr<CElfVirtColorsELF32> m_pVirtColor32 = std::make_unique<CElfVirtColorsELF32>();
    std::unique_ptr<CElfVirtColorsELF64> m_pVirtColor64 = std::make_unique<CElfVirtColorsELF64>();
	HEXCTRL::IHexCtrlPtr m_myHex{ HEXCTRL::CreateHexCtrl() };
    HEXCTRL::IHexCtrlPtr m_SectionDetail{ HEXCTRL::CreateHexCtrl() };

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ELFPARSE_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedOk();
	afx_msg void OnTvnSelchangedTreeProgSect(NMHDR* pNMHDR, LRESULT* pResult);
    CTreeCtrl m_TreeProgSect;
    CListCtrl m_ListProSec;
    afx_msg void OnBnClickedBtnShowinfo();
};
