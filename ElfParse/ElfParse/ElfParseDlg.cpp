
// ElfParseDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "ElfParse.h"
#include "ElfParseDlg.h"
#include "afxdialogex.h"
#include <cstring>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


namespace
{
	// 将整数格式化为按类型宽度补零的大写十六进制（如 0x08048000）
	template <class TValue>
	CString FormatHex(TValue tValue)
	{
		CString strValue;
		strValue.Format(_T("0x%0*llX"), static_cast<int>(sizeof(TValue) * 2),
			static_cast<unsigned long long>(tValue));
		return strValue;
	}

	// 十六进制后附带十进制值（如 0x0034 (52)）
	template <class TValue>
	CString FormatHexWithDecimal(TValue tValue)
	{
		CString strValue;
		strValue.Format(_T("0x%0*llX (%llu)"), static_cast<int>(sizeof(TValue) * 2),
			static_cast<unsigned long long>(tValue),
			static_cast<unsigned long long>(tValue));
		return strValue;
	}

	CString FormatElfClass(unsigned char ucClass)
	{
		CString strValue;
		switch (ucClass)
		{
		case ELFCLASS32:
			strValue.Format(_T("%02X (ELF32)"), ucClass);
			break;
		case ELFCLASS64:
			strValue.Format(_T("%02X (ELF64)"), ucClass);
			break;
		default:
			strValue.Format(_T("%02X (Unknown)"), ucClass);
			break;
		}
		return strValue;
	}

	CString FormatElfOsAbi(unsigned char ucOsAbi)
	{
		const TCHAR* pszName = _T("Unknown");
		switch (ucOsAbi)
		{
		case ELFOSABI_NONE:    pszName = _T("NONE");    break;
		case ELFOSABI_HPUX:    pszName = _T("HPUX");    break;
		case ELFOSABI_NETBSD:  pszName = _T("NETBSD");  break;
		case ELFOSABI_LINUX:   pszName = _T("LINUX");   break;
		case ELFOSABI_SOLARIS: pszName = _T("SOLARIS"); break;
		case ELFOSABI_AIX:     pszName = _T("AIX");     break;
		case ELFOSABI_IRIX:    pszName = _T("IRIX");    break;
		case ELFOSABI_FREEBSD: pszName = _T("FREEBSD"); break;
		case ELFOSABI_TRU64:   pszName = _T("TRU64");   break;
		case ELFOSABI_MODESTO: pszName = _T("MODESTO"); break;
		case ELFOSABI_OPENBSD: pszName = _T("OPENBSD"); break;
		default: break;
		}
		CString strValue;
		strValue.Format(_T("%02X (%s)"), ucOsAbi, pszName);
		return strValue;
	}

	// 清空对话框上全部 ELF 头字段编辑框
	void ClearElfHeaderEdits(CWnd* pWnd)
	{
		const UINT arrCtrlIDs[] = {
			IDC_EDIT_e_ident, IDC_EDIT_EI_CLASS, IDC_EDIT_EI_OSABI,
			IDC_EDIT_e_type, IDC_EDIT_e_machine, IDC_EDIT_e_version,
			IDC_EDIT_e_entry, IDC_EDIT_e_phoff, IDC_EDIT_e_shoff,
			IDC_EDIT_e_flags, IDC_EDIT_e_ehsize, IDC_EDIT_e_phentsize,
			IDC_EDIT_e_phnum, IDC_EDIT_e_shentsize, IDC_EDIT_e_shnum,
			IDC_EDIT_e_shstrndx
		};
		for (UINT uCtrlID : arrCtrlIDs)
		{
			pWnd->SetDlgItemText(uCtrlID, _T(""));
		}
	}

	// 按 EHDR 结构填充 ELF 头字段编辑框（Elf32_Ehdr / Elf64_Ehdr 共用）
	template <class TEhdr>
	void FillElfHeaderEdits(CWnd* pWnd, const TEhdr& stEhdr)
	{
		CString strIdent;
		for (int i = 0; i < EI_NIDENT; ++i)
		{
			CString strByte;
			strByte.Format(_T("%02X"), stEhdr.e_ident[i]);
			if (i != 0)
			{
				strIdent += _T(' ');
			}
			strIdent += strByte;
		}
		pWnd->SetDlgItemText(IDC_EDIT_e_ident, strIdent);
		pWnd->SetDlgItemText(IDC_EDIT_EI_CLASS, FormatElfClass(stEhdr.e_ident[EI_CLASS]));
		pWnd->SetDlgItemText(IDC_EDIT_EI_OSABI, FormatElfOsAbi(stEhdr.e_ident[EI_OSABI]));
		pWnd->SetDlgItemText(IDC_EDIT_e_type, FormatHex(stEhdr.e_type));
		pWnd->SetDlgItemText(IDC_EDIT_e_machine, FormatHex(stEhdr.e_machine));
		pWnd->SetDlgItemText(IDC_EDIT_e_version, FormatHex(stEhdr.e_version));
		pWnd->SetDlgItemText(IDC_EDIT_e_entry, FormatHex(stEhdr.e_entry));
		pWnd->SetDlgItemText(IDC_EDIT_e_phoff, FormatHex(stEhdr.e_phoff));
		pWnd->SetDlgItemText(IDC_EDIT_e_shoff, FormatHex(stEhdr.e_shoff));
		pWnd->SetDlgItemText(IDC_EDIT_e_flags, FormatHex(stEhdr.e_flags));
		pWnd->SetDlgItemText(IDC_EDIT_e_ehsize, FormatHexWithDecimal(stEhdr.e_ehsize));
		pWnd->SetDlgItemText(IDC_EDIT_e_phentsize, FormatHexWithDecimal(stEhdr.e_phentsize));
		pWnd->SetDlgItemText(IDC_EDIT_e_phnum, FormatHexWithDecimal(stEhdr.e_phnum));
		pWnd->SetDlgItemText(IDC_EDIT_e_shentsize, FormatHexWithDecimal(stEhdr.e_shentsize));
		pWnd->SetDlgItemText(IDC_EDIT_e_shnum, FormatHexWithDecimal(stEhdr.e_shnum));
		pWnd->SetDlgItemText(IDC_EDIT_e_shstrndx, FormatHexWithDecimal(stEhdr.e_shstrndx));
	}

	// ELF32/ELF64 头类型对应的 Program/Section 头类型
	template <class TEhdr> struct ElfHeaderTraits;
	template <> struct ElfHeaderTraits<Elf32_Ehdr>
	{
		using TPhdr = Elf32_Phdr;
		using TShdr = Elf32_Shdr;
		using TSym = Elf32_Sym;
		static constexpr bool bIs64 = false;
	};
	template <> struct ElfHeaderTraits<Elf64_Ehdr>
	{
		using TPhdr = Elf64_Phdr;
		using TShdr = Elf64_Shdr;
		using TSym = Elf64_Sym;
		static constexpr bool bIs64 = true;
	};

	const TCHAR* GetProgramTypeName(unsigned long long uType)
	{
		switch (uType)
		{
		case PT_NULL:    return _T("PT_NULL");
		case PT_LOAD:    return _T("PT_LOAD");
		case PT_DYNAMIC: return _T("PT_DYNAMIC");
		case PT_INTERP:  return _T("PT_INTERP");
		case PT_NOTE:    return _T("PT_NOTE");
		case PT_SHLIB:   return _T("PT_SHLIB");
		case PT_PHDR:    return _T("PT_PHDR");
		case PT_TLS:     return _T("PT_TLS");
		default:         return nullptr;
		}
	}

	const TCHAR* GetSectionTypeName(unsigned long long uType)
	{
		switch (uType)
		{
		case SHT_NULL:          return _T("SHT_NULL");
		case SHT_PROGBITS:      return _T("SHT_PROGBITS");
		case SHT_SYMTAB:        return _T("SHT_SYMTAB");
		case SHT_STRTAB:        return _T("SHT_STRTAB");
		case SHT_RELA:          return _T("SHT_RELA");
		case SHT_HASH:          return _T("SHT_HASH");
		case SHT_DYNAMIC:       return _T("SHT_DYNAMIC");
		case SHT_NOTE:          return _T("SHT_NOTE");
		case SHT_NOBITS:        return _T("SHT_NOBITS");
		case SHT_REL:           return _T("SHT_REL");
		case SHT_SHLIB:         return _T("SHT_SHLIB");
		case SHT_DYNSYM:        return _T("SHT_DYNSYM");
		case SHT_INIT_ARRAY:    return _T("SHT_INIT_ARRAY");
		case SHT_FINI_ARRAY:    return _T("SHT_FINI_ARRAY");
		case SHT_PREINIT_ARRAY: return _T("SHT_PREINIT_ARRAY");
		case SHT_GROUP:         return _T("SHT_GROUP");
		case SHT_SYMTAB_SHNDX:  return _T("SHT_SYMTAB_SHNDX");
		default:                return nullptr;
		}
	}

	template <class TValue>
	CString FormatHexWithName(TValue tValue, const TCHAR* pszName)
	{
		CString strValue;
		if (pszName != nullptr)
		{
			strValue.Format(_T("0x%0*llX (%s)"), static_cast<int>(sizeof(TValue) * 2),
				static_cast<unsigned long long>(tValue), pszName);
		}
		else
		{
			strValue.Format(_T("0x%0*llX"), static_cast<int>(sizeof(TValue) * 2),
				static_cast<unsigned long long>(tValue));
		}
		return strValue;
	}

	CString FormatProgramFlags(unsigned long long uFlags)
	{
		CString strNames;
		if (uFlags & PF_R)
		{
			strNames += _T('R');
		}
		if (uFlags & PF_W)
		{
			if (!strNames.IsEmpty()) strNames += _T('|');
			strNames += _T('W');
		}
		if (uFlags & PF_X)
		{
			if (!strNames.IsEmpty()) strNames += _T('|');
			strNames += _T('X');
		}
		if (strNames.IsEmpty())
		{
			strNames = _T("无");
		}
		CString strValue;
		strValue.Format(_T("0x%08llX (%s)"), uFlags, strNames.GetString());
		return strValue;
	}

	const TCHAR* GetSymbolBindName(unsigned int uBind)
	{
		switch (uBind)
		{
		case STB_LOCAL:  return _T("LOCAL");
		case STB_GLOBAL: return _T("GLOBAL");
		case STB_WEAK:   return _T("WEAK");
		default:         return nullptr;
		}
	}

	const TCHAR* GetSymbolTypeName(unsigned int uType)
	{
		switch (uType)
		{
		case STT_NOTYPE:  return _T("NOTYPE");
		case STT_OBJECT:  return _T("OBJECT");
		case STT_FUNC:    return _T("FUNC");
		case STT_SECTION: return _T("SECTION");
		case STT_FILE:    return _T("FILE");
		case STT_TLS:     return _T("TLS");
		default:          return nullptr;
		}
	}

	const TCHAR* GetSymbolVisibilityName(unsigned int uVis)
	{
		switch (uVis)
		{
		case STV_DEFAULT:   return _T("DEFAULT");
		case STV_INTERNAL:  return _T("INTERNAL");
		case STV_HIDDEN:    return _T("HIDDEN");
		case STV_PROTECTED: return _T("PROTECTED");
		default:            return nullptr;
		}
	}

	CString FormatSymbolInfo(unsigned char ucInfo)
	{
		const unsigned int uBind = ucInfo >> 4;
		const unsigned int uType = ucInfo & 0x0F;
		CString strNames;
		const TCHAR* pszBind = GetSymbolBindName(uBind);
		if (pszBind != nullptr)
		{
			strNames += pszBind;
		}
		else
		{
			CString strTemp;
			strTemp.Format(_T("BIND_%u"), uBind);
			strNames += strTemp;
		}
		strNames += _T(", ");
		const TCHAR* pszType = GetSymbolTypeName(uType);
		if (pszType != nullptr)
		{
			strNames += pszType;
		}
		else
		{
			CString strTemp;
			strTemp.Format(_T("TYPE_%u"), uType);
			strNames += strTemp;
		}
		CString strValue;
		strValue.Format(_T("0x%02X (%s)"), ucInfo, strNames.GetString());
		return strValue;
	}

	CString FormatSymbolVisibility(unsigned char ucOther)
	{
		const unsigned int uVis = ucOther & 0x03;
		const TCHAR* pszVis = GetSymbolVisibilityName(uVis);
		CString strValue;
		if (pszVis != nullptr)
		{
			strValue.Format(_T("0x%02X (%s)"), ucOther, pszVis);
		}
		else
		{
			strValue.Format(_T("0x%02X (VIS_%u)"), ucOther, uVis);
		}
		return strValue;
	}

	// 从指定节（字符串表）中按偏移读取以 NUL 结尾的字符串
	template <class TEhdr>
	CString GetStringFromSection(const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr,
		unsigned long long uSectionIndex, unsigned long long uOffset)
	{
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;

		if (uOffset == 0 || uSectionIndex >= stEhdr.e_shnum || stEhdr.e_shentsize < sizeof(TShdr))
		{
			return CString();
		}
		const unsigned long long uShOff =
			stEhdr.e_shoff + uSectionIndex * stEhdr.e_shentsize;
		if (uShOff + sizeof(TShdr) > uBufLen)
		{
			return CString();
		}
		TShdr stStrShdr;
		memcpy(&stStrShdr, pBuf + uShOff, sizeof(stStrShdr));
		if (uOffset >= stStrShdr.sh_size)
		{
			return CString();
		}
		const unsigned long long uBeg = stStrShdr.sh_offset + uOffset;
		if (uBeg >= uBufLen)
		{
			return CString();
		}
		unsigned long long uEnd = stStrShdr.sh_offset + stStrShdr.sh_size;
		if (uEnd > uBufLen)
		{
			uEnd = uBufLen;
		}
		CString strName;
		for (unsigned long long i = uBeg; i < uEnd; ++i)
		{
			if (pBuf[i] == 0 || strName.GetLength() >= 255)
			{
				break;
			}
			strName += static_cast<TCHAR>(pBuf[i]);
		}
		return strName;
	}

	// 解析节名：sh_name 是 e_shstrndx 指向的字符串表中的字节偏移
	template <class TEhdr>
	CString GetSectionName(const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr,
		unsigned long long uNameOffset)
	{
		if (stEhdr.e_shstrndx == SHN_UNDEF)
		{
			return CString();
		}
		return GetStringFromSection(pBuf, uBufLen, stEhdr,
			static_cast<unsigned long long>(stEhdr.e_shstrndx), uNameOffset);
	}

	// 按节索引解析节名
	template <class TEhdr>
	CString GetSectionNameByIndex(const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr,
		unsigned int uIndex)
	{
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;

		if (uIndex >= stEhdr.e_shnum || stEhdr.e_shentsize < sizeof(TShdr))
		{
			return CString();
		}
		const unsigned long long uShOff =
			stEhdr.e_shoff + static_cast<unsigned long long>(uIndex) * stEhdr.e_shentsize;
		if (uShOff + sizeof(TShdr) > uBufLen)
		{
			return CString();
		}
		TShdr stShdr;
		memcpy(&stShdr, pBuf + uShOff, sizeof(stShdr));
		return GetSectionName(pBuf, uBufLen, stEhdr, stShdr.sh_name);
	}

	// 符号所属节的显示文本（st_shndx）
	template <class TEhdr>
	CString FormatSymbolShndx(const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr,
		unsigned int uShndx)
	{
		const unsigned short usShndx = static_cast<unsigned short>(uShndx);
		if (uShndx == SHN_UNDEF)
		{
			return FormatHexWithName(usShndx, _T("SHN_UNDEF"));
		}
		if (uShndx == SHN_ABS)
		{
			return FormatHexWithName(usShndx, _T("SHN_ABS"));
		}
		if (uShndx == SHN_COMMON)
		{
			return FormatHexWithName(usShndx, _T("SHN_COMMON"));
		}
		if (uShndx == SHN_XINDEX)
		{
			return FormatHexWithName(usShndx, _T("SHN_XINDEX"));
		}
		if (uShndx < stEhdr.e_shnum)
		{
			CString strSecName = GetSectionNameByIndex(pBuf, uBufLen, stEhdr, uShndx);
			if (strSecName.IsEmpty())
			{
				strSecName = _T("(无名称)");
			}
			CString strName;
			strName.Format(_T("%u, %s"), uShndx, strSecName.GetString());
			return FormatHexWithName(usShndx, strName.GetString());
		}
		return FormatHexWithName(usShndx, nullptr);
	}

	// 构建 Program/Section 条目树；返回 true 表示存在无法解析或未加载的表项
	template <class TEhdr>
	bool BuildProgSectTree(CTreeCtrl& tree, std::vector<ElfTreeItemInfo>& vecItems,
		const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr)
	{
		using TPhdr = typename ElfHeaderTraits<TEhdr>::TPhdr;
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;
		using TSym = typename ElfHeaderTraits<TEhdr>::TSym;

		bool bTruncated = false;
		tree.DeleteAllItems();
		vecItems.clear();

		if (stEhdr.e_phnum > 0)
		{
			if (stEhdr.e_phentsize < sizeof(TPhdr))
			{
				bTruncated = true;
			}
			else
			{
				for (unsigned int i = 0; i < stEhdr.e_phnum; ++i)
				{
					const unsigned long long uOff =
						stEhdr.e_phoff + static_cast<unsigned long long>(i) * stEhdr.e_phentsize;
					if (uOff + sizeof(TPhdr) > uBufLen)
					{
						bTruncated = true;
						break;
					}
					CString strItem;
					strItem.Format(_T("%u Program Header"), i);
					HTREEITEM hItem = tree.InsertItem(strItem, TVI_ROOT, TVI_LAST);
					ElfTreeItemInfo stInfo;
					stInfo.eKind = ElfTreeItemKind::ProgramHeader;
					stInfo.uIndex = i;
					vecItems.push_back(stInfo);
					tree.SetItemData(hItem, static_cast<DWORD_PTR>(vecItems.size()));
				}
			}
		}

		if (stEhdr.e_shnum > 0)
		{
			if (stEhdr.e_shentsize < sizeof(TShdr))
			{
				bTruncated = true;
			}
			else
			{
				for (unsigned int i = 0; i < stEhdr.e_shnum; ++i)
				{
					const unsigned long long uOff =
						stEhdr.e_shoff + static_cast<unsigned long long>(i) * stEhdr.e_shentsize;
					if (uOff + sizeof(TShdr) > uBufLen)
					{
						bTruncated = true;
						break;
					}
					TShdr stShdr;
					memcpy(&stShdr, pBuf + uOff, sizeof(stShdr));
					CString strName = GetSectionName(pBuf, uBufLen, stEhdr, stShdr.sh_name);
					if (strName.IsEmpty())
					{
						strName = _T("(无名称)");
					}
					CString strItem;
					strItem.Format(_T("%u Section: %s"), i, strName.GetString());
					HTREEITEM hItem = tree.InsertItem(strItem, TVI_ROOT, TVI_LAST);
					ElfTreeItemInfo stInfo;
					stInfo.eKind = ElfTreeItemKind::Section;
					stInfo.uIndex = i;
					vecItems.push_back(stInfo);
					tree.SetItemData(hItem, static_cast<DWORD_PTR>(vecItems.size()));

					// 符号表节：仅插入一个“符号表”子节点，点击后在右侧列表展开全部符号
					if ((stShdr.sh_type == SHT_SYMTAB || stShdr.sh_type == SHT_DYNSYM)
						&& stShdr.sh_entsize >= sizeof(TSym))
					{
						HTREEITEM hSymItem = tree.InsertItem(_T("Symbol 符号表"), hItem, TVI_LAST);
						ElfTreeItemInfo stSymInfo;
						stSymInfo.eKind = ElfTreeItemKind::SymbolTable;
						stSymInfo.uSection = i;
						vecItems.push_back(stSymInfo);
						tree.SetItemData(hSymItem, static_cast<DWORD_PTR>(vecItems.size()));
						tree.Expand(hItem, TVE_EXPAND);
					}
				}
			}
		}

		return bTruncated;
	}

	template <class TEhdr>
	void FillProgSectDetails(CListCtrl& list, const unsigned char* pBuf, size_t uBufLen,
		const TEhdr& stEhdr, bool bSection, unsigned int uIndex)
	{
		using TPhdr = typename ElfHeaderTraits<TEhdr>::TPhdr;
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;

		list.DeleteAllItems();
		auto AddRow = [&list](const CString& strName, const CString& strValue)
		{
			const int nIndex = list.GetItemCount();
			list.InsertItem(nIndex, strName);
			list.SetItemText(nIndex, 1, strValue);
		};

		if (bSection)
		{
			if (uIndex >= stEhdr.e_shnum || stEhdr.e_shentsize < sizeof(TShdr))
			{
				return;
			}
			const unsigned long long uOff =
				stEhdr.e_shoff + static_cast<unsigned long long>(uIndex) * stEhdr.e_shentsize;
			if (uOff + sizeof(TShdr) > uBufLen)
			{
				return;
			}
			TShdr stShdr;
			memcpy(&stShdr, pBuf + uOff, sizeof(stShdr));
			CString strName = GetSectionName(pBuf, uBufLen, stEhdr, stShdr.sh_name);
			if (strName.IsEmpty())
			{
				strName = _T("无名称");
			}
			AddRow(_T("sh_name（节名称）"), FormatHexWithName(stShdr.sh_name, strName.GetString()));
			AddRow(_T("sh_type（节类型）"), FormatHexWithName(stShdr.sh_type, GetSectionTypeName(stShdr.sh_type)));
			AddRow(_T("sh_flags（节标志）"), FormatHex(stShdr.sh_flags));
			AddRow(_T("sh_addr（虚拟地址）"), FormatHex(stShdr.sh_addr));
			AddRow(_T("sh_offset（文件中的偏移）"), FormatHex(stShdr.sh_offset));
			AddRow(_T("sh_size（节大小）"), FormatHexWithDecimal(stShdr.sh_size));
			AddRow(_T("sh_link（关联节索引）"), FormatHexWithDecimal(stShdr.sh_link));
			AddRow(_T("sh_info（附加信息）"), FormatHexWithDecimal(stShdr.sh_info));
			AddRow(_T("sh_addralign（地址对齐）"), FormatHexWithDecimal(stShdr.sh_addralign));
			AddRow(_T("sh_entsize（表项大小）"), FormatHexWithDecimal(stShdr.sh_entsize));
		}
		else
		{
			if (uIndex >= stEhdr.e_phnum || stEhdr.e_phentsize < sizeof(TPhdr))
			{
				return;
			}
			const unsigned long long uOff =
				stEhdr.e_phoff + static_cast<unsigned long long>(uIndex) * stEhdr.e_phentsize;
			if (uOff + sizeof(TPhdr) > uBufLen)
			{
				return;
			}
			TPhdr stPhdr;
			memcpy(&stPhdr, pBuf + uOff, sizeof(stPhdr));
			AddRow(_T("p_type（段类型）"), FormatHexWithName(stPhdr.p_type, GetProgramTypeName(stPhdr.p_type)));
			if (ElfHeaderTraits<TEhdr>::bIs64)
			{
				AddRow(_T("p_flags（段标志）"), FormatProgramFlags(stPhdr.p_flags));
				AddRow(_T("p_offset（文件中的偏移）"), FormatHex(stPhdr.p_offset));
				AddRow(_T("p_vaddr（虚拟地址）"), FormatHex(stPhdr.p_vaddr));
				AddRow(_T("p_paddr（物理地址）"), FormatHex(stPhdr.p_paddr));
				AddRow(_T("p_filesz（文件中的大小）"), FormatHexWithDecimal(stPhdr.p_filesz));
				AddRow(_T("p_memsz（内存中的大小）"), FormatHexWithDecimal(stPhdr.p_memsz));
				AddRow(_T("p_align（对齐）"), FormatHexWithDecimal(stPhdr.p_align));
			}
			else
			{
				AddRow(_T("p_offset（文件中的偏移）"), FormatHex(stPhdr.p_offset));
				AddRow(_T("p_vaddr（虚拟地址）"), FormatHex(stPhdr.p_vaddr));
				AddRow(_T("p_paddr（物理地址）"), FormatHex(stPhdr.p_paddr));
				AddRow(_T("p_filesz（文件中的大小）"), FormatHexWithDecimal(stPhdr.p_filesz));
				AddRow(_T("p_memsz（内存中的大小）"), FormatHexWithDecimal(stPhdr.p_memsz));
				AddRow(_T("p_flags（段标志）"), FormatProgramFlags(stPhdr.p_flags));
				AddRow(_T("p_align（对齐）"), FormatHexWithDecimal(stPhdr.p_align));
			}
		}
	}

	bool BuildProgSectTreeForClass(CTreeCtrl& tree, std::vector<ElfTreeItemInfo>& vecItems,
		const unsigned char* pBuf, size_t uBufLen, unsigned char ucClass)
	{
		if (ucClass == ELFCLASS32)
		{
			return BuildProgSectTree(tree, vecItems, pBuf, uBufLen,
				*reinterpret_cast<const Elf32_Ehdr*>(pBuf));
		}
		if (ucClass == ELFCLASS64)
		{
			return BuildProgSectTree(tree, vecItems, pBuf, uBufLen,
				*reinterpret_cast<const Elf64_Ehdr*>(pBuf));
		}
		return false;
	}

	void FillProgSectDetailsForClass(CListCtrl& list, const unsigned char* pBuf, size_t uBufLen,
		unsigned char ucClass, bool bSection, unsigned int uIndex)
	{
		if (ucClass == ELFCLASS32)
		{
			FillProgSectDetails(list, pBuf, uBufLen,
				*reinterpret_cast<const Elf32_Ehdr*>(pBuf), bSection, uIndex);
		}
		else if (ucClass == ELFCLASS64)
		{
			FillProgSectDetails(list, pBuf, uBufLen,
				*reinterpret_cast<const Elf64_Ehdr*>(pBuf), bSection, uIndex);
		}
	}

	// 详情列表列布局：普通节点两列；符号表节点为“序号/名称/值/大小/绑定类型/所属节”
	void SetupDetailColumns(CListCtrl& list, bool bSymbolTable)
	{
		const int nTarget = bSymbolTable ? 6 : 2;
		if (list.GetHeaderCtrl()->GetItemCount() == nTarget)
		{
			return;
		}
		while (list.GetHeaderCtrl()->GetItemCount() > 0)
		{
			list.DeleteColumn(0);
		}
		if (bSymbolTable)
		{
			list.InsertColumn(0, _T("序号"), LVCFMT_RIGHT, 45);
			list.InsertColumn(1, _T("名称"), LVCFMT_LEFT, 120);
			list.InsertColumn(2, _T("值"), LVCFMT_LEFT, 150);
			list.InsertColumn(3, _T("大小"), LVCFMT_LEFT, 180);
			list.InsertColumn(4, _T("绑定/类型"), LVCFMT_LEFT, 150);
			list.InsertColumn(5, _T("所属节"), LVCFMT_LEFT, 140);
		}
		else
		{
			list.InsertColumn(0, _T("项目"), LVCFMT_LEFT, 160);
			list.InsertColumn(1, _T("值"), LVCFMT_LEFT, 300);
		}
	}

	// 符号表全部条目（每行一个 Elf32_Sym/Elf64_Sym）
	template <class TEhdr>
	void FillSymbolTable(CListCtrl& list, const unsigned char* pBuf, size_t uBufLen,
		const TEhdr& stEhdr, unsigned int uSection)
	{
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;
		using TSym = typename ElfHeaderTraits<TEhdr>::TSym;

		list.DeleteAllItems();
		if (uSection >= stEhdr.e_shnum || stEhdr.e_shentsize < sizeof(TShdr))
		{
			return;
		}
		const unsigned long long uShOff =
			stEhdr.e_shoff + static_cast<unsigned long long>(uSection) * stEhdr.e_shentsize;
		if (uShOff + sizeof(TShdr) > uBufLen)
		{
			return;
		}
		TShdr stShdr;
		memcpy(&stShdr, pBuf + uShOff, sizeof(stShdr));
		if (stShdr.sh_entsize < sizeof(TSym))
		{
			return;
		}
		const unsigned long long uCount = stShdr.sh_size / stShdr.sh_entsize;
		for (unsigned long long i = 0; i < uCount; ++i)
		{
			const unsigned long long uSymOff =
				stShdr.sh_offset + i * stShdr.sh_entsize;
			if (uSymOff + sizeof(TSym) > uBufLen)
			{
				break;
			}
			TSym stSym;
			memcpy(&stSym, pBuf + uSymOff, sizeof(stSym));
			CString strName = GetStringFromSection(pBuf, uBufLen, stEhdr, stShdr.sh_link, stSym.st_name);
			if (strName.IsEmpty())
			{
				strName = _T("(无名称)");
			}
			CString strIndex;
			strIndex.Format(_T("%llu"), i);
			const int nRow = list.InsertItem(list.GetItemCount(), strIndex);
			list.SetItemText(nRow, 1, strName);
			list.SetItemText(nRow, 2, FormatHex(stSym.st_value));
			list.SetItemText(nRow, 3, FormatHexWithDecimal(stSym.st_size));
			list.SetItemText(nRow, 4, FormatSymbolInfo(stSym.st_info));
			list.SetItemText(nRow, 5, FormatSymbolShndx(pBuf, uBufLen, stEhdr, stSym.st_shndx));
		}
	}

	void FillSymbolTableForClass(CListCtrl& list, const unsigned char* pBuf, size_t uBufLen,
		unsigned char ucClass, unsigned int uSection)
	{
		if (ucClass == ELFCLASS32)
		{
			FillSymbolTable(list, pBuf, uBufLen,
				*reinterpret_cast<const Elf32_Ehdr*>(pBuf), uSection);
		}
		else if (ucClass == ELFCLASS64)
		{
			FillSymbolTable(list, pBuf, uBufLen,
				*reinterpret_cast<const Elf64_Ehdr*>(pBuf), uSection);
		}
	}

	// 取表项指向的文件内容范围（Phdr: p_offset/p_filesz；Shdr: sh_offset/sh_size）
	template <class TEhdr>
	bool GetProgSectContentSpan(const unsigned char* pBuf, size_t uBufLen, const TEhdr& stEhdr,
		bool bSection, unsigned int uIndex, const unsigned char** ppData, size_t* puSize)
	{
		using TPhdr = typename ElfHeaderTraits<TEhdr>::TPhdr;
		using TShdr = typename ElfHeaderTraits<TEhdr>::TShdr;

		unsigned long long uContentOff = 0;
		unsigned long long uContentSize = 0;

		if (bSection)
		{
			if (uIndex >= stEhdr.e_shnum || stEhdr.e_shentsize < sizeof(TShdr))
			{
				return false;
			}
			const unsigned long long uEntryOff =
				stEhdr.e_shoff + static_cast<unsigned long long>(uIndex) * stEhdr.e_shentsize;
			if (uEntryOff + sizeof(TShdr) > uBufLen)
			{
				return false;
			}
			TShdr stShdr;
			memcpy(&stShdr, pBuf + uEntryOff, sizeof(stShdr));
			if (stShdr.sh_type == SHT_NOBITS)
			{
				// 如 .bss：在文件中不占空间，没有可显示的内容
				return false;
			}
			uContentOff = stShdr.sh_offset;
			uContentSize = stShdr.sh_size;
		}
		else
		{
			if (uIndex >= stEhdr.e_phnum || stEhdr.e_phentsize < sizeof(TPhdr))
			{
				return false;
			}
			const unsigned long long uEntryOff =
				stEhdr.e_phoff + static_cast<unsigned long long>(uIndex) * stEhdr.e_phentsize;
			if (uEntryOff + sizeof(TPhdr) > uBufLen)
			{
				return false;
			}
			TPhdr stPhdr;
			memcpy(&stPhdr, pBuf + uEntryOff, sizeof(stPhdr));
			uContentOff = stPhdr.p_offset;
			uContentSize = stPhdr.p_filesz;
		}

		if (uContentSize == 0 || uContentOff >= uBufLen)
		{
			return false;
		}
		size_t uSize = static_cast<size_t>(uContentSize);
		const size_t uAvail = uBufLen - static_cast<size_t>(uContentOff);
		if (uSize > uAvail)
		{
			uSize = uAvail;
		}
		*ppData = pBuf + uContentOff;
		*puSize = uSize;
		return true;
	}

	template <class TEhdr>
	void FillProgSectHex(IHexCtrl* pHex, const unsigned char* pBuf, size_t uBufLen,
		const TEhdr& stEhdr, bool bSection, unsigned int uIndex)
	{
		const unsigned char* pData = nullptr;
		size_t uSize = 0;
		if (!GetProgSectContentSpan(pBuf, uBufLen, stEhdr, bSection, uIndex, &pData, &uSize))
		{
			pHex->ClearData();
			return;
		}
		HEXDATA hd;
		hd.spnData = { reinterpret_cast<std::byte*>(const_cast<unsigned char*>(pData)), uSize };
		pHex->SetData(hd);
	}

	void FillProgSectHexForClass(IHexCtrl* pHex, const unsigned char* pBuf, size_t uBufLen,
		unsigned char ucClass, bool bSection, unsigned int uIndex)
	{
		if (ucClass == ELFCLASS32)
		{
			FillProgSectHex(pHex, pBuf, uBufLen,
				*reinterpret_cast<const Elf32_Ehdr*>(pBuf), bSection, uIndex);
		}
		else if (ucClass == ELFCLASS64)
		{
			FillProgSectHex(pHex, pBuf, uBufLen,
				*reinterpret_cast<const Elf64_Ehdr*>(pBuf), bSection, uIndex);
		}
		else
		{
			pHex->ClearData();
		}
	}
}


// CElfParseDlg 对话框



CElfParseDlg::CElfParseDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_ELFPARSE_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	m_pFileBuf = NULL;
	m_BufLen = 0;
	m_bShowDetail = FALSE;
}

void CElfParseDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TREE_PROGSECT, m_TreeProgSect);
	DDX_Control(pDX, IDC_LIST_PROSEC, m_ListProSec);
}

BEGIN_MESSAGE_MAP(CElfParseDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDOK, &CElfParseDlg::OnBnClickedOk)
	ON_NOTIFY(TVN_SELCHANGED, IDC_TREE_PROGSECT, &CElfParseDlg::OnTvnSelchangedTreeProgSect)
	ON_BN_CLICKED(IDC_BTN_SHOWINFO, &CElfParseDlg::OnBnClickedBtnShowinfo)
END_MESSAGE_MAP()


// CElfParseDlg 消息处理程序

BOOL CElfParseDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码
	m_myHex->CreateDialogCtrl(IDC_CUSTOM_ELFHEADER, m_hWnd);

#if 0
	auto pTpl = m_myHex->GetTemplates();
	// 第一步：加载并注册模板文件
	bool ok = pTpl->AddTemplateFile(_T("D:\\work\\broadeng\\ElfParse\\ElfParse\\elf32_ehdr.json"));
	if (!ok)
	{
		// 文件不存在、json 格式错误、schema 校验失败
	}
	// 第二步：在文件偏移 0 的位置应用该模板（ELF header 在 0）
	auto optTplId = pTpl->ApplyTemplate(_T("D:\\work\\broadeng\\ElfParse\\ElfParse\\elf32_ehdr.json"), 0);
	if (optTplId.has_value())
	{
		// 应用成功，拿到 ID，后续可以用 DisapplyByID 取消
		auto tplId = optTplId.value();
	}
#endif

	m_ListProSec.InsertColumn(0, _T("项目"), LVCFMT_LEFT, 160);
	m_ListProSec.InsertColumn(1, _T("值"), LVCFMT_LEFT, 300);
	m_ListProSec.SetExtendedStyle(m_ListProSec.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_SectionDetail->CreateDialogCtrl(IDC_CUSTOM_DETAIL, m_hWnd);

	// 详情 HexCtrl 与右侧列表同位置同大小，初始隐藏
	CRect rcList;
	m_ListProSec.GetWindowRect(&rcList);
	ScreenToClient(&rcList);
	HWND hDetailWnd = m_SectionDetail->GetWndHandle(EHexWnd::WND_MAIN);
	if (hDetailWnd != nullptr)
	{
		::SetWindowPos(hDetailWnd, nullptr, rcList.left, rcList.top, rcList.Width(), rcList.Height(),
			SWP_NOZORDER | SWP_NOACTIVATE);
		::ShowWindow(hDetailWnd, SW_HIDE);
	}

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CElfParseDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CElfParseDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CElfParseDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CElfParseDlg::OnBnClickedOk()
{
	// TODO: 在此添加控件通知处理程序代码
	//CDialogEx::OnOK();
	OPENFILENAME ofn;			// common dialog box structure
	HWND hwnd = this->m_hWnd;	// owner window
	TCHAR fileName[MAX_PATH] = { 0 };

	CString strFileName;
	GetDlgItemText(IDC_EDIT_FILE, strFileName);
	_tcscpy_s(fileName, _countof(fileName), strFileName);
	// Initialize OPENFILENAME
	ZeroMemory(&ofn, sizeof(OPENFILENAME));
	ofn.lStructSize = sizeof(OPENFILENAME);
	ofn.hwndOwner = hwnd;
	ofn.lpstrFile = fileName;
	ofn.nMaxFile = sizeof(fileName);
	ofn.lpstrFilter = _T("ELF files(*.*)\0*.*\0");
	ofn.nFilterIndex = 1;
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.lpstrTitle = _T("打开文件");
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

	// Display the Open dialog box. 
	if (GetOpenFileName(&ofn) == FALSE) {
		return;
	}
	this->GetDlgItem(IDC_EDIT_FILE)->SetWindowText(fileName);
	
	GetDlgItemText(IDC_EDIT_FILE, strFileName);
	DWORD dwAttr = GetFileAttributes(strFileName);
	if (dwAttr == INVALID_FILE_ATTRIBUTES)
	{
		MessageBox(_T("路径错误或文件不存在！"));
	}
	else
	{
		const int FILE_BUF_SIZE = sizeof(Elf64_Ehdr);
		HANDLE hf = ::CreateFile(strFileName, GENERIC_READ, 0, NULL, 
			OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		DWORD dwFileSizeHigh = 0;
		DWORD dwFilesize = ::GetFileSize(hf, &dwFileSizeHigh);
		if ((dwFilesize == INVALID_FILE_SIZE) || (dwFilesize <= 0)) {
			MessageBox(_T("文件错误!"), _T("Error"), MB_OK);
			return;
		}
		if (dwFilesize < FILE_BUF_SIZE) {
			MessageBox(_T("文件太小，非法ELF文件"), _T("Error"), MB_OK);
			return;
		}
		if (m_pFileBuf) {
			m_SectionDetail->ClearData();
			free(m_pFileBuf);
			m_pFileBuf = NULL;
			m_BufLen = 0;
		}
		m_pFileBuf = (unsigned char *)malloc(dwFilesize);
		if (!m_pFileBuf) {
			MessageBox(_T("文件太大，内存分配失败，部分加载解析"), _T("Error"), MB_OK);
			m_BufLen = dwFilesize / 10 < FILE_BUF_SIZE ? FILE_BUF_SIZE : dwFilesize / 10;
			m_pFileBuf = (unsigned char*)malloc(m_BufLen);
			if (!m_pFileBuf) {
				MessageBox(_T("内存分配失败，请检查"), _T("Error"), MB_OK);
				return;
			}
		}
		else {
			m_BufLen = dwFilesize;
		}
		DWORD dwRead = 0;
		if (!ReadFile(hf, m_pFileBuf, m_BufLen, &dwRead, NULL) || dwRead != m_BufLen) {
			int iErr;
			TCHAR szError[128] = { 0 };
			iErr = GetLastError();
			_tcprintf(szError, _T("文件读取错误!\r\n错误代码: %d"), iErr);
			MessageBox(szError, _T("Error"), MB_OK);
			free(m_pFileBuf);
			m_pFileBuf = NULL;
			m_BufLen = 0;
			return;
		}
		::CloseHandle(hf);

		// 打开新文件先清空字段编辑框与表条目，避免残留上一个文件的值
		ClearElfHeaderEdits(this);
		m_TreeProgSect.DeleteAllItems();
		m_ListProSec.DeleteAllItems();
		m_SectionDetail->ClearData();
		m_vecTreeItems.clear();

		// 校验 ELF magic
		if (m_pFileBuf[EI_MAG0] != ELFMAG0 || m_pFileBuf[EI_MAG1] != ELFMAG1
			|| m_pFileBuf[EI_MAG2] != ELFMAG2 || m_pFileBuf[EI_MAG3] != ELFMAG3) {
			MessageBox(_T("不是有效的 ELF 文件（magic 校验失败）！"), _T("Error"), MB_OK | MB_ICONERROR);
			return;
		}

		// 暂不支持大端或未指定字节序的 ELF：仍显示十六进制内容，但不填充字段
		const bool bLittleEndian = (m_pFileBuf[EI_DATA] == ELFDATA2LSB);
		if (!bLittleEndian) {
			MessageBox(_T("暂不支持大端或未知字节序的 ELF 文件，仅显示十六进制内容。"),
				_T("警告"), MB_OK | MB_ICONWARNING);
		}

		HEXDATA hds;
		unsigned int renderSz = FILE_BUF_SIZE;
		const unsigned char ucClass = m_pFileBuf[EI_CLASS];
		if (ucClass == ELFCLASS32) {
			renderSz = sizeof(Elf32_Ehdr);
			hds.pHexVirtColors = m_pVirtColor32.get(); // 绑定32位着色器
			if (bLittleEndian) {
				const Elf32_Ehdr* pHeader = reinterpret_cast<const Elf32_Ehdr*>(m_pFileBuf);
				FillElfHeaderEdits(this, *pHeader);
			}
		}
		else if (ucClass == ELFCLASS64) {
			hds.pHexVirtColors = m_pVirtColor64.get(); // 绑定64位着色器
			if (bLittleEndian) {
				const Elf64_Ehdr* pHeader = reinterpret_cast<const Elf64_Ehdr*>(m_pFileBuf);
				FillElfHeaderEdits(this, *pHeader);
			}
		}
		else {
			CString strMsg;
			strMsg.Format(_T("未知的 ELF 文件类别（EI_CLASS = %02X）！"), ucClass);
			MessageBox(strMsg, _T("Error"), MB_OK | MB_ICONERROR);
		}
		hds.spnData = { reinterpret_cast<std::byte*>(m_pFileBuf), renderSz};
		m_myHex->SetData(hds);

		// 构建 Program/Section 头表条目树（仅小端）
		if (bLittleEndian && (ucClass == ELFCLASS32 || ucClass == ELFCLASS64)) {
			if (BuildProgSectTreeForClass(m_TreeProgSect, m_vecTreeItems, m_pFileBuf, m_BufLen, ucClass)) {
				MessageBox(_T("部分表项无法解析（文件未完全加载或表项大小异常）。"),
					_T("警告"), MB_OK | MB_ICONWARNING);
			}
		}
	}
}

void CElfParseDlg::OnTvnSelchangedTreeProgSect(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	*pResult = 0;
	if (m_pFileBuf == nullptr || pNMTreeView->itemNew.hItem == nullptr)
	{
		m_ListProSec.DeleteAllItems();
		m_SectionDetail->ClearData();
		return;
	}
	const unsigned char ucClass = m_pFileBuf[EI_CLASS];
	if (m_pFileBuf[EI_DATA] != ELFDATA2LSB || (ucClass != ELFCLASS32 && ucClass != ELFCLASS64))
	{
		m_ListProSec.DeleteAllItems();
		m_SectionDetail->ClearData();
		return;
	}
	const DWORD_PTR dwData = m_TreeProgSect.GetItemData(pNMTreeView->itemNew.hItem);
	if (dwData == 0 || dwData > m_vecTreeItems.size())
	{
		m_ListProSec.DeleteAllItems();
		m_SectionDetail->ClearData();
		return;
	}
	const ElfTreeItemInfo& stInfo = m_vecTreeItems[static_cast<size_t>(dwData) - 1];
	switch (stInfo.eKind)
	{
	case ElfTreeItemKind::ProgramHeader:
		SetupDetailColumns(m_ListProSec, false);
		FillProgSectDetailsForClass(m_ListProSec, m_pFileBuf, m_BufLen, ucClass, false, stInfo.uIndex);
		FillProgSectHexForClass(m_SectionDetail.get(), m_pFileBuf, m_BufLen, ucClass, false, stInfo.uIndex);
		break;
	case ElfTreeItemKind::Section:
		SetupDetailColumns(m_ListProSec, false);
		FillProgSectDetailsForClass(m_ListProSec, m_pFileBuf, m_BufLen, ucClass, true, stInfo.uIndex);
		FillProgSectHexForClass(m_SectionDetail.get(), m_pFileBuf, m_BufLen, ucClass, true, stInfo.uIndex);
		break;
	case ElfTreeItemKind::SymbolTable:
		SetupDetailColumns(m_ListProSec, true);
		FillSymbolTableForClass(m_ListProSec, m_pFileBuf, m_BufLen, ucClass, stInfo.uSection);
		FillProgSectHexForClass(m_SectionDetail.get(), m_pFileBuf, m_BufLen, ucClass, true, stInfo.uSection);
		break;
	}
}

void CElfParseDlg::OnBnClickedBtnShowinfo()
{
	// TODO: 在此添加控件通知处理程序代码
	if (!m_pFileBuf)
		return;
	m_bShowDetail = !m_bShowDetail;
	HWND hDetailWnd = m_SectionDetail->GetWndHandle(EHexWnd::WND_MAIN);
	if (m_bShowDetail) {
		m_ListProSec.ShowWindow(SW_HIDE);
		if (hDetailWnd != nullptr)
			::ShowWindow(hDetailWnd, SW_SHOW);
		SetDlgItemText(IDC_BTN_SHOWINFO, _T("显示头概况信息"));
	}
	else {
		if (hDetailWnd != nullptr)
			::ShowWindow(hDetailWnd, SW_HIDE);
		m_ListProSec.ShowWindow(SW_SHOW);
		SetDlgItemText(IDC_BTN_SHOWINFO, _T("显示节HEX内容"));
	}
}
