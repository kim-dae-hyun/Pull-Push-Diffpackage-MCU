// DhDiffGeneratorDlg.cpp : implementation file
//

#include "stdafx.h"
#include "DhDiffGenerator.h"
#include "DhDiffGeneratorDlg.h"
#include "afxdialogex.h"
#include "tinyxml2.h"

#define TI_IMAGE
//#define FULL_PACKGE_GENERAGE

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define GAP_HIGHT 23 //100

#ifdef __cplusplus
extern "C"
{
#endif
#ifndef uint32_t
typedef unsigned int       uint32_t;
#endif
extern uint32_t msp_compress(const void *src, void *dst, uint32_t length);
extern uint32_t msp_decompress(const void *src, void *dst, uint32_t length);
#ifdef __cplusplus
}
#endif
// CAboutDlg dialog used for App About


int CompareAddressIncrease(const void *elem1, const void *elem2)
{
	AddressInfoType* p1 = (AddressInfoType*)elem1;
	AddressInfoType* p2 = (AddressInfoType*)elem2;
	return (p1->address - p2->address);
}

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
public:
//	void ConvertOrgImg2FotaImg();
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


// CDhDiffGeneratorDlg dialog
int percentage = 0;
void SetProgress(int percent)
{
	percentage = percent;
}


CDhDiffGeneratorDlg::CDhDiffGeneratorDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(IDD_DhDiffGenerator_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	mStrNewPath = _T("");
	mStrBasePath = _T("");
}

void CDhDiffGeneratorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_EDIT_TI_IMAGE_PATH, mEditNewImagePath);
	DDX_Control(pDX, IDC_TAB_EDIT, mTabCtrl);
	DDX_Control(pDX, IDC_EDIT_BOOT_IMAGE_PATH, mEditBaseImagePath);
	DDX_Control(pDX, IDC_CHECK_TI_IMAGE, mCheckTiImg);
	//	DDX_Control(pDX, IDC_CHECK_BZIP_COMPRESS, mCheckBzCompress);
	DDX_Control(pDX, IDC_CHECK_SAVE_DEBUG_INFO, mCheckSaveDebugInfo);
	//  DDX_Control(pDX, IDC_EDIT_NEW_VER, mEditBaseVer);
	DDX_Control(pDX, IDC_EDIT_NEW_VER, mEditNewVer);
	DDX_Control(pDX, IDC_EDIT_BASE_VER, mEditBaseVer);
	DDX_Control(pDX, IDC_CHECK_SUFFIX_ARRAY, mCheckUseSuffixArray);
	DDX_Control(pDX, IDC_CHECK_TI_TXT_OUTPUT, mCheckTiTxtOutPut);
	DDX_Control(pDX, IDC_EDIT_TI_TXT_OUT_ADDRESS, mEditTiTxtOutAdd);
	DDX_Control(pDX, IDC_CHECK_CREAGE_BIN_IMAGE, mCreateBinImage);
	DDX_Control(pDX, IDC_RADIO_PULL_PREFER, mRadioPullPrefer);
}

BEGIN_MESSAGE_MAP(CDhDiffGeneratorDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON_OPEN, &CDhDiffGeneratorDlg::OnBnClickedButtonOpenNew)
	ON_BN_CLICKED(IDC_BUTTON_CONVERT, &CDhDiffGeneratorDlg::OnBnClickedButtonConvert)
	ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_EDIT, &CDhDiffGeneratorDlg::OnSelchangeTabEdit)
	ON_BN_CLICKED(IDC_BUTTON_OPEN_BOOT, &CDhDiffGeneratorDlg::OnBnClickedButtonOpenBase)
	ON_BN_CLICKED(IDC_BUTTON_CLEAN, &CDhDiffGeneratorDlg::OnBnClickedButtonClean)
	ON_BN_CLICKED(IDC_CHECK_SAVE_DEBUG_INFO, &CDhDiffGeneratorDlg::OnBnClickedCheckSaveDebugInfo)
	ON_BN_CLICKED(IDC_CHECK_TI_TXT_OUTPUT, &CDhDiffGeneratorDlg::OnBnClickedCheckTiTxtOutput)
	ON_BN_CLICKED(IDC_CHECK_TI_IMAGE, &CDhDiffGeneratorDlg::OnBnClickedCheckTiImage)
END_MESSAGE_MAP()


// CDhDiffGeneratorDlg message handlers

BOOL CDhDiffGeneratorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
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

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	pBaseBinBuf = NULL;
	pBaseBinVectorBuf = NULL;
	pNewBinBuf = NULL;
	pNewBinVectorBuf = NULL;
	pTargetShiftBuf = NULL;
	pTargetFragBuf = NULL;
	pTargetOutputBuf = NULL;
	pTargetFileBuf = NULL;
	pTargetBaseFileBuf = NULL;

	pCompressedTargetFileBuf = NULL;
	mTabCtrl.InsertItem(0, "Base");
	mTabCtrl.InsertItem(1, "New");
	mTabCtrl.InsertItem(2, "Diff");
#ifdef FULL_PACKGE_GENERAGE
	mTabCtrl.InsertItem(3, "Full");
#endif

	RECT rect;
	//mTabCtrl.GetWindowRect(&rect);
	mTabCtrl.GetClientRect(&rect);
	rect.top += GAP_HIGHT;

	pFont = new CFont;
	VERIFY(pFont->CreateFont(
		16,                        // nHeight
		0,                         // nWidth
		0,                         // nEscapement
		0,                         // nOrientation
		FW_NORMAL,                 // nWeight
		FALSE,                     // bItalic
		FALSE,                     // bUnderline
		0,                         // cStrikeOut
		ANSI_CHARSET,              // nCharSet
		OUT_DEFAULT_PRECIS,        // nOutPrecision
		CLIP_DEFAULT_PRECIS,       // nClipPrecision
		DEFAULT_QUALITY,           // nQuality
		DEFAULT_PITCH,  // nPitchAndFamily
		"맑은고딕"));                 // lpszFacename
	LOGFONT log;
	CFont m_stylefont;
	GetFont()->GetLogFont(&log);

	m_stylefont.CreateFontIndirect(&log);

	mEditBaseFile.Create(WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | ES_AUTOVSCROLL, rect, &mTabCtrl, 0);
	mEditBaseFile.SetWideView(TRUE);
	mEditBaseFile.SetInsertMode(FALSE);
	mEditBaseFile.ShowAllAscii(FALSE);
	mEditBaseFile.ShowWindow(SW_HIDE);

	mEditNewFile.Create(WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | ES_AUTOVSCROLL, rect, &mTabCtrl, 1);
	mEditNewFile.SetWideView(TRUE);
	mEditNewFile.SetInsertMode(FALSE);
	mEditNewFile.ShowAllAscii(FALSE);
	mEditNewFile.ShowWindow(SW_HIDE);

	mEditHexDiff.Create(WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | ES_AUTOVSCROLL, rect, &mTabCtrl, 2);
	mEditHexDiff.SetWideView(TRUE);
	mEditHexDiff.SetInsertMode(FALSE);
	mEditHexDiff.ShowAllAscii(FALSE);
	mEditHexDiff.ShowWindow(SW_HIDE);

#ifdef FULL_PACKGE_GENERAGE
	mEditHexFull.Create(WS_CHILD | WS_CLIPCHILDREN | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | ES_AUTOVSCROLL, rect, &mTabCtrl, 3);
	mEditHexFull.SetWideView(FALSE);
	mEditHexFull.SetInsertMode(FALSE);
	mEditHexFull.ShowAllAscii(FALSE);
	mEditHexFull.ShowWindow(SW_HIDE);
#endif
	mEditTiTxtOutAdd.SetLimitText(5);
	mEditTiTxtOutAdd.SetWindowText("10000");
	mEditTiTxtOutAdd.EnableWindow(FALSE);

	mEditBaseFile.ShowWindow(SW_SHOW);
	m_pCurrTab = &mEditBaseFile;

	mCheckUseSuffixArray.SetCheck(TRUE);

	mCheckTiImg.SetCheck(TRUE);
	mCreateBinImage.SetCheck(TRUE);
	mCheckTiTxtOutPut.SetCheck(TRUE);

	mRadioPullPrefer.SetCheck(TRUE);
	delete pFont;
	pFont = NULL;
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CDhDiffGeneratorDlg::OnSysCommand(UINT nID, LPARAM lParam)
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

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CDhDiffGeneratorDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CDhDiffGeneratorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CDhDiffGeneratorDlg::OnBnClickedButtonOpenBase()
{
	CFile cf;
	int nBytesRead;
	LPTSTR pstr;
	int i;
	CString szFilter;
	if (mCheckTiImg.GetCheck())
		szFilter = "TI Binary (*.atxt)|*.atxt||";
	else
		szFilter = "Binary (*.bin)|*.bin|All File (*.*)|*.*||";

	CFileDialog dlg(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter);

	if (IDOK != dlg.DoModal())
		return;
	mStrBasePath = dlg.GetPathName();
	mEditBaseImagePath.SetWindowText(mStrBasePath);

	if (!cf.Open(mStrBasePath, CFile::modeRead))
	{
		AfxMessageBox(_T("File could not be opened"), MB_ICONERROR);
		mStrBasePath = "";
		mEditBaseImagePath.SetWindowText(mStrBasePath);
		return;
	}
	basefileSize = (int)cf.GetLength();
	if (pTargetBaseFileBuf)
	{
		delete pTargetBaseFileBuf;
		pTargetBaseFileBuf = NULL;
	}
	pTargetBaseFileBuf = new char[basefileSize + 100];

	cf.Seek(0, CFile::begin);
	pstr = BaseFileStr.GetBuffer(basefileSize + 21);
	nBytesRead = cf.Read(pstr, basefileSize);
	cf.Close();

	for (i = 0; i < 20; i++)
		pstr[nBytesRead + i] = ' ';
	pstr[nBytesRead + 20] = 0;
	BaseFileStr.ReleaseBuffer();

	mEditBaseFile.SetWindowText(BaseFileStr);

	mTabCtrl.SetCurSel(0);

	mEditBaseFile.ShowWindow(SW_SHOW);
	mEditNewFile.ShowWindow(SW_HIDE);
	mEditHexDiff.ShowWindow(SW_HIDE);
#ifdef FULL_PACKGE_GENERAGE
	mEditHexFull.ShowWindow(SW_HIDE);
#endif

	m_pCurrTab = &mEditBaseFile;

	if (pBaseBinBuf != NULL)
		delete pBaseBinBuf;
	pBaseBinBuf = new unsigned char[MAX_FILE_SIZE];

	if (pBaseBinVectorBuf != NULL)
		delete pBaseBinVectorBuf;
	pBaseBinVectorBuf = new unsigned char[VECTOR_END_ADDRESS - VECTOR_START_ADDRESS + 2];

	if (mCheckTiImg.GetCheck())
	{
		ProcessLenghArraryBase();
		ConvertTiImg2BinImgBase();
		mEditBaseFile.SetData(pBaseBinBuf, basebin_len);
	}
}

void CDhDiffGeneratorDlg::OnBnClickedButtonOpenNew()
{
	// TODO: Add your control notification handler code here
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	CFile cf;
	int nBytesRead;
	LPTSTR pstr;
	int i;
	CString szFilter;

	if (mCheckTiImg.GetCheck())
		szFilter = "TI Binary (*.atxt)|*.atxt||";
	else
		szFilter = "Binary (*.bin)|*.bin|All File (*.*)|*.*||";

	CFileDialog dlg(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, szFilter);

	if (IDOK != dlg.DoModal())
		return;
	mStrNewPath = dlg.GetPathName();
	mEditNewImagePath.SetWindowText(mStrNewPath);

	if (!cf.Open(mStrNewPath, CFile::modeRead))
	{
		AfxMessageBox(_T("File could not be opened"), MB_ICONERROR);
		mStrNewPath = "";
		mEditNewImagePath.SetWindowText(mStrNewPath);
		return;
	}
	newfileSize = (int)cf.GetLength();
	if (pTargetFileBuf)
	{
		delete pTargetFileBuf;
		pTargetFileBuf = NULL;
	}
	pTargetFileBuf = new char[MAX_FILE_SIZE];

	cf.Seek(0, CFile::begin);
	pstr = NewFileStr.GetBuffer(newfileSize + 21);
	nBytesRead = cf.Read(pstr, newfileSize);
	cf.Close();

	for (i = 0; i < 20; i++)
		pstr[nBytesRead + i] = ' ';
	pstr[nBytesRead + 20] = 0;
	NewFileStr.ReleaseBuffer();

	mEditNewFile.SetWindowText(NewFileStr);


	mTabCtrl.SetCurSel(1);
	mEditBaseFile.ShowWindow(SW_HIDE);
	mEditNewFile.ShowWindow(SW_SHOW);
	mEditHexDiff.ShowWindow(SW_HIDE);
#ifdef 	FULL_PACKGE_GENERAGE
	mEditHexFull.ShowWindow(SW_HIDE);
#endif
	m_pCurrTab = &mEditNewFile;

	if (pNewBinBuf != NULL)
		delete pNewBinBuf;
	pNewBinBuf = new unsigned char[newfileSize];

	if (pNewBinVectorBuf != NULL)
		delete pNewBinVectorBuf;
	pNewBinVectorBuf = new unsigned char[VECTOR_END_ADDRESS - VECTOR_START_ADDRESS + 2];

	if (mCheckTiImg.GetCheck())
	{
		ProcessLenghArraryNew();
		ConvertTiImg2BinImgNew();
		mEditNewFile.SetData(pNewBinBuf, newbin_len);
	}
}


BOOL CDhDiffGeneratorDlg::ConvertOrgImg2FullPackageFotaImg()
{
#if 0
	CFile cf;
	CFileException e;
	int offset;
	int i;
	int SubLen;
	CString TargetFileName;
	CFileFind finder;
	CString StrTemp;
	unsigned char TempAddress[2] = { 0, };

	unsigned short address;

	pDataFrag = (DataFragSaveType*)(pTargetFileBuf+ sizeof(unsigned short));
	SubLen = 0;
	pDataFrag->Length = 0;
	TargetLen = 2;
	for (i = 0; i < NewImgOffsetArr.GetCount(); i++)
	{
		Str2Hex(TempAddress, NewFileStr.Mid(NewImgOffsetArr.GetAt(i)+1,4));
		address = (TempAddress[0]<<8) + TempAddress[1];
		if (address >= PERMENET_DATA_AREA_START && address <= PERMENET_DATA_AREA_END)
			continue;
		pDataFrag->Address = address;
		pDataFrag->Length = Str2Hex(pDataFrag->DataArr, NewFileStr.Mid(NewImgOffsetArr.GetAt(i)+5, NewImgLengthArr.GetAt(i)));
		TargetLen += (pDataFrag->Length + 4);
		pDataFrag = (DataFragSaveType*)(pDataFrag->DataArr + pDataFrag->Length);
	}
	if (TargetLen > FOTA_FULL_PACKAGE_IMAGE_MAX_SIZE)
	{
		CString strtemp;
		strtemp.Format("Fota Image size is over than MAX size(%d)", FOTA_FULL_PACKAGE_IMAGE_MAX_SIZE);
		AfxMessageBox(strtemp, MB_ICONERROR);
		return FALSE;
	}

	*(unsigned short*)pTargetFileBuf = TargetLen;
	
	offset = mStrNewPath.ReverseFind('.');
	TargetFileName = mStrNewPath.Mid(0, offset) + "_full.up";
	i = 0;
	while (1)
	{
		if (!finder.FindFile(TargetFileName))
			break;
		i++;
		StrTemp.Format("_full(%d)", i);
		TargetFileName = mStrNewPath.Mid(0, offset) + StrTemp +".up";
	}

	if(!cf.Open(TargetFileName, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return FALSE;
	}
	cf.Write(pTargetFileBuf, TargetLen);
	cf.Close();
#ifdef	FULL_PACKGE_GENERAGE
	mEditHexFull.SetData((BYTE*)pTargetFileBuf, TargetLen);

	mEditNewFile.ShowWindow(SW_HIDE);
	mEditHexFull.ShowWindow(SW_SHOW);
	m_pCurrTab = &mEditHexFull;
	mTabCtrl.SetCurSel(3);
#endif

	CString StrUp;
	CString DownAddStr;
	address = (unsigned short)strtol(DownAddStr, NULL, 16);
	StrUp.Format("@%04X\r\n", address & 0xFFFF);
	i = 0;
	while (1)
	{
		StrTemp.Format("%02X ", pTargetFileBuf[i] & 0xFF);
		i++;
		StrUp += StrTemp;
		if (i >= TargetLen)
			break;
		if (i % 16 == 0)
			StrUp += "\r\n";
	}
	StrUp += " \r\nq\r\n";

	offset = mStrNewPath.ReverseFind('.');
	TargetFileName = mStrNewPath.Mid(0, offset)+"_full_up" + ".txt";
	i = 0;
	while (1)
	{
		if (!finder.FindFile(TargetFileName))
			break;
		i++;
		StrTemp.Format("_full(%d)", i);
		TargetFileName = mStrNewPath.Mid(0, offset) + "_up" + StrTemp + ".txt";
	}

	if (!cf.Open(TargetFileName, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return FALSE;
	}
	cf.Write(StrUp, StrUp.GetLength());
	cf.Close();


#endif
	return TRUE;
}


BOOL CDhDiffGeneratorDlg::DestroyWindow()
{
	// TODO: Add your specialized code here and/or call the base class

	if (pBaseBinBuf)
	{
		delete pBaseBinBuf;
		pBaseBinBuf = NULL;
	}
	if (pBaseBinVectorBuf)
	{
		delete pBaseBinVectorBuf;
		pBaseBinVectorBuf = NULL;
	}
	if (pNewBinBuf)
	{
		delete pNewBinBuf;
		pNewBinBuf = NULL;
	}
	if (pNewBinVectorBuf)
	{
		delete pNewBinVectorBuf;
		pNewBinVectorBuf = NULL;
	}

	if (pTargetShiftBuf)
	{
		delete pTargetShiftBuf;
		pTargetShiftBuf = NULL;
	}
	if (pTargetFragBuf)
	{
		delete pTargetFragBuf;
		pTargetFragBuf = NULL;
	}
	if (pTargetOutputBuf)
	{
		delete pTargetOutputBuf;
		pTargetOutputBuf = NULL;
	}

	if (pTargetFileBuf)
	{
		delete pTargetFileBuf;
		pTargetFileBuf = NULL;
	}

	if (pTargetBaseFileBuf)
	{
		delete pTargetBaseFileBuf;
		pTargetBaseFileBuf = NULL;
	}

	if (pFont)
	{
		delete pFont;
		pFont = NULL;
	}

	return CDialogEx::DestroyWindow();
}


void CDhDiffGeneratorDlg::OnBnClickedButtonConvert()
{
	int newimgoffset = 0;
	int baseimgoffset = 0;
	unsigned char TempAddress[2] = { 0 };

	unsigned char* pShiftOutput = NULL;
	unsigned char* pFragOutput = NULL;
	unsigned char* pShiftOutputVector = NULL;
	unsigned char* pFragOutputVector = NULL;

	int Shiftlen = 0;
	int Fraglen = 0;
	int ShiftVectorlen = 0;
	int FragVectorlen = 0;
	int offset;
	int offset2;
	unsigned char* pHexEditBuf;
	int HexEditLen;
	CString DebugFilePath;

	if (mStrBasePath.IsEmpty())
	{
		AfxMessageBox("Base Img file is not selected!!", MB_ICONERROR);
		return;
	}

	if (mStrNewPath.IsEmpty())
	{
		AfxMessageBox("New Img file is not selected!!", MB_ICONERROR);
		return;
	}
	
	if (!mCheckTiImg.GetCheck())
	{
		memcpy(pBaseBinBuf, BaseFileStr.GetBuffer(0), basefileSize);
		basebin_len = basefileSize;
		memcpy(pNewBinBuf, NewFileStr.GetBuffer(0), newfileSize);
		newbin_len = newfileSize;
	}
	if (basebin_len >= MAX_FILE_SIZE)
	{
		AfxMessageBox("Base Img file is obove 64KB!!", MB_ICONERROR);
		return;
	}
	if (newbin_len >= MAX_FILE_SIZE)
	{
		AfxMessageBox("New Img file is obove 64KB!!", MB_ICONERROR);
		return;
	}

	DhDiffInstance.SetSuffixArrayAlgorithm(mCheckUseSuffixArray.GetCheck());
	DhDiffInstance.SetDebugInfoFileOut(mCheckSaveDebugInfo.GetCheck());

	if(mRadioPullPrefer.GetCheck())
		DhDiffInstance.SetPreffredOperation(PULL_OPERATION_PREFERRED);
	else
		DhDiffInstance.SetPreffredOperation(PUSH_OPERATION_PREFERRED);

	if (mCheckSaveDebugInfo.GetCheck())
	{
		offset = mStrBasePath.ReverseFind('\\');
		DebugFilePath = mStrBasePath.Left(offset+1);
		DhDiffInstance.SetDebugInfoFilePath(DebugFilePath.GetBuffer(0));
	}
	
	//DhDiffInstance.SetBZipCompress(mCheckBzCompress.GetCheck());
	DhDiffInstance.SetData(pBaseBinBuf, basebin_len, pNewBinBuf, newbin_len);



	DhDiffInstance.GenerateDiffPackage(SetProgress, APP_START_ADDRESS);

	if (mCheckTiImg.GetCheck())
	{
		pShiftOutput = DhDiffInstance.GetShiftDataPtr();
		Shiftlen = DhDiffInstance.GetShiftDataLen();
		if (pTargetShiftBuf)
			delete pTargetShiftBuf;
		pTargetShiftBuf = (unsigned char*)malloc(Shiftlen + sizeof(DATA_TYPE));
		memcpy(pTargetShiftBuf + sizeof(DATA_TYPE), pShiftOutput, Shiftlen);
		*(DATA_TYPE *)pTargetShiftBuf = Shiftlen;

		pFragOutput = DhDiffInstance.GetFragDataPtr();
		Fraglen = DhDiffInstance.GetFragDataLen();
		if (pTargetFragBuf)
			delete pTargetFragBuf;
		pTargetFragBuf = (unsigned char*)malloc(Fraglen + sizeof(DATA_TYPE));
		memcpy(pTargetFragBuf + sizeof(DATA_TYPE), pFragOutput, Fraglen);
		*(DATA_TYPE *)pTargetFragBuf = Fraglen;

		if (baseVectorbin_len > 0 || newVectorbin_len)
		{
			DhDiffInstance.SetData(pBaseBinVectorBuf, baseVectorbin_len, pNewBinVectorBuf, newVectorbin_len);
			DhDiffInstance.GenerateDiffPackage(SetProgress, VECTOR_START_ADDRESS);

			pShiftOutputVector = DhDiffInstance.GetShiftDataPtr();
			ShiftVectorlen = DhDiffInstance.GetShiftDataLen();
			if (ShiftVectorlen > 0)
				pTargetShiftBuf = (unsigned char*)realloc(pTargetShiftBuf, Shiftlen + ShiftVectorlen + sizeof(DATA_TYPE));
			memcpy(pTargetShiftBuf + Shiftlen + sizeof(DATA_TYPE), pShiftOutputVector, ShiftVectorlen);
			*(DATA_TYPE *)pTargetShiftBuf = Shiftlen + ShiftVectorlen;

			pFragOutputVector = DhDiffInstance.GetFragDataPtr();
			FragVectorlen = DhDiffInstance.GetFragDataLen();
			if (FragVectorlen > 0)
				pTargetFragBuf = (unsigned char*)realloc(pTargetFragBuf, Fraglen + FragVectorlen + sizeof(DATA_TYPE));
			memcpy(pTargetFragBuf + Fraglen + sizeof(DATA_TYPE), pFragOutputVector, FragVectorlen);
			*(DATA_TYPE *)pTargetFragBuf = Fraglen + FragVectorlen;
		}

		TargetOutputLen = sizeof(FotaImagHeaderType) + Shiftlen + ShiftVectorlen + Fraglen + FragVectorlen + sizeof(DATA_TYPE) + sizeof(DATA_TYPE);
		TargetOutputLen = (TargetOutputLen + 1) & 0xFFFFFFFE; //짝수개로 만든다..
		pTargetOutputBuf = (unsigned char*)malloc((TargetOutputLen+1)& 0xFFFFFFFE);//짝수 개로 반든다..
		pTargetOutputBuf[TargetOutputLen - 1] = 0x00; //마지막에 0x00으로 만든다.. TI의 HW CRC개산은 uin16단위로 계산되므로.. 짝수개로 맞추어 준다..
		memset(pTargetOutputBuf, 0xFF, sizeof(FotaImagHeaderType)); //header는 reserved 영역이 있으므로.. 0xff로 채운다..

		pTargetOutputHeader = (FotaImagHeaderType*)pTargetOutputBuf;
		pTargetOutputHeader->crc_len = TargetOutputLen - CRC_DATA_OFFSET;
		pTargetOutputHeader->base_ver = (BaseVersionArr[1] << 8) + BaseVersionArr[0];
		pTargetOutputHeader->target_ver = (NewVersionArr[1] << 8) + NewVersionArr[0];
		pTargetOutputHeader->new_app_rst = NewAppRstVector;

		pTargetOutputData = (unsigned char*)(pTargetOutputBuf + sizeof(FotaImagHeaderType));

		memcpy(pTargetOutputData, pTargetShiftBuf, Shiftlen + ShiftVectorlen + sizeof(DATA_TYPE));
		memcpy(pTargetOutputData + Shiftlen + ShiftVectorlen + sizeof(DATA_TYPE), pTargetFragBuf, Fraglen + FragVectorlen + sizeof(DATA_TYPE));


		//위 데이타를 채운 후에 CRC를 계산해야 한다..
		pTargetOutputHeader->crc_val = CRCInstance.fast_crc16(CRC_INIT, pTargetOutputBuf + CRC_DATA_OFFSET, pTargetOutputHeader->crc_len);
		offset = mStrBasePath.ReverseFind('.');
		Packageoutputfilename = mStrBasePath.Left(offset) + "-2-";

		offset = mStrNewPath.ReverseFind('.');
		offset2 = mStrNewPath.ReverseFind(_T('\\'));
		Packageoutputfilename += (mStrNewPath.Mid(offset2 + 1, offset - offset2 - 1) + ".up");

		DhDiffInstance.SaveFile(LPSTR(LPCTSTR(Packageoutputfilename)), pTargetOutputBuf, TargetOutputLen);

		pHexEditBuf = pTargetOutputBuf;
		HexEditLen = TargetOutputLen;

		if (mCheckTiTxtOutPut.GetCheck())
		{
			SaveTiTxtOutputFile(pHexEditBuf, HexEditLen);
		}

	}
	else
	{
		offset = mStrBasePath.ReverseFind('.');
		Packageoutputfilename = mStrBasePath.Left(offset) + "-2-";

		offset = mStrNewPath.ReverseFind('.');
		offset2 = mStrNewPath.ReverseFind(_T('\\'));
		Packageoutputfilename += (mStrNewPath.Mid(offset2 + 1, offset - offset2 - 1) + ".up");

		if (!DhDiffInstance.SaveDiffPackage(LPSTR(LPCTSTR(Packageoutputfilename))))
			return;
		pHexEditBuf = DhDiffInstance.GetDiffPackageBuf();
		HexEditLen = DhDiffInstance.GetDiffPackageBufLen();

		if (mCheckTiTxtOutPut.GetCheck())
		{
			SaveTiTxtOutputFile(pHexEditBuf, HexEditLen);
		}

	}


	mEditHexDiff.SetData((BYTE*)pHexEditBuf, HexEditLen);
	mEditBaseFile.ShowWindow(SW_HIDE);
	mEditNewFile.ShowWindow(SW_HIDE);
	mEditHexDiff.ShowWindow(SW_SHOW);
	m_pCurrTab = &mEditHexDiff;
	mTabCtrl.SetCurSel(2);
	AfxMessageBox("Diff Image was generaged!!", MB_OK);

	#if FULL_PACKGE_GENERAGE
	if (ConvertOrgImg2FullPackageFotaImg()) //Full Package
	{
		AfxMessageBox("Full Package Fota Image was generated and saved successfully!", MB_ICONINFORMATION);
	}
	else
	{
		AfxMessageBox("Full Package Fota Image generate was failed!", MB_ICONERROR);
	}
	#endif
}

int CDhDiffGeneratorDlg::Str2Hex(unsigned char* pDiffOutPut, unsigned char* pInput, int size)
{
	int i;
	int index = 0;
	char tmpdata1 = -1;
	char tmpdata2 = -1;

	for (i = 0; i < size; i++)
	{
		if (tmpdata1 == -1)
		{
			tmpdata1 = (char)pInput[i];
			if (!isdigit(tmpdata1) && !(tmpdata1 >= 'a' && tmpdata1 <= 'f') && !(tmpdata1 >= 'A' && tmpdata1 <= 'F'))
			{
				tmpdata1 = -1;
				//				tmpdata2 = -1;
				continue;
			}
		}
		else if (tmpdata2 == -1)
		{
			tmpdata2 = (char)pInput[i];
			if (!isdigit(tmpdata2) && !(tmpdata2 >= 'a' && tmpdata2 <= 'f') && !(tmpdata2 >= 'A' && tmpdata2 <= 'F'))
			{
				tmpdata1 = -1;
				tmpdata2 = -1;
				continue;
			}
			tmpdata1 = (char)(isdigit(tmpdata1) ? tmpdata1 - '0' : tolower(tmpdata1) - 'a' + 10);
			tmpdata2 = (char)(isdigit(tmpdata2) ? tmpdata2 - '0' : tolower(tmpdata2) - 'a' + 10);
			if (pDiffOutPut != NULL)
				pDiffOutPut[index++] = (tmpdata1 << 4) + tmpdata2;
			tmpdata1 = -1;
			tmpdata2 = -1;
		}
	}
	return index;

}


int CDhDiffGeneratorDlg::Str2Hex(unsigned char* pDiffOutPut, CString  InputStr)
{

	int i;
	int size;
	int index = 0;
	char tmpdata1 = -1;
	char tmpdata2 = -1;
	size = InputStr.GetLength();

	for (i = 0; i < size; i++)
	{
		if (tmpdata1 == -1)
		{
			tmpdata1 = (char)InputStr.GetAt(i);
			if (!isdigit(tmpdata1) && !(tmpdata1 >= 'a' && tmpdata1 <= 'f') && !(tmpdata1 >= 'A' && tmpdata1 <= 'F'))
			{
				tmpdata1 = -1;
				//				tmpdata2 = -1;
				continue;
			}
		}
		else if (tmpdata2 == -1)
		{
			tmpdata2 = (char)InputStr.GetAt(i);
			if (!isdigit(tmpdata2) && !(tmpdata2 >= 'a' && tmpdata2 <= 'f') && !(tmpdata2 >= 'A' && tmpdata2 <= 'F'))
			{
				tmpdata1 = -1;
				tmpdata2 = -1;
				continue;
			}
			tmpdata1 = (char)(isdigit(tmpdata1) ? tmpdata1 - '0' : tolower(tmpdata1) - 'a' + 10);
			tmpdata2 = (char)(isdigit(tmpdata2) ? tmpdata2 - '0' : tolower(tmpdata2) - 'a' + 10);
			if (pDiffOutPut != NULL)
				pDiffOutPut[index++] = (tmpdata1 << 4) + tmpdata2;
			tmpdata1 = -1;
			tmpdata2 = -1;
		}
	}
	return index;
}


void CDhDiffGeneratorDlg::OnSelchangeTabEdit(NMHDR *pNMHDR, LRESULT *pResult)
{
	// TODO: Add your control notification handler code here
	int iSelect = mTabCtrl.GetCurSel();
	if (m_pCurrTab != NULL)
	{
		m_pCurrTab->ShowWindow(SW_HIDE);
		m_pCurrTab = NULL;
	}

	switch (iSelect)
	{
	case 0:
		mEditBaseFile.ShowWindow(SW_SHOW);
		m_pCurrTab = &mEditBaseFile;
		break;
	case 1:
		mEditNewFile.ShowWindow(SW_SHOW);
		m_pCurrTab = &mEditNewFile;
		break;

	case 2:
		mEditHexDiff.ShowWindow(SW_SHOW);
		m_pCurrTab = &mEditHexDiff;
		break;
#ifdef FULL_PACKGE_GENERAGE
	case 3:
		mEditHexFull.ShowWindow(SW_SHOW);
		m_pCurrTab = &mEditHexFull;
		break;
#endif
	}
	*pResult = 0;
}


BOOL CDhDiffGeneratorDlg::ProcessLenghArraryBase()
{
	int offset;
	int i;
	int SubLen;
	unsigned char TempAddress[2] = { 0, };
	AddressInfoType AddressInfoTemp;
	CString RsetVectorAddStr;
	CString RsetVectorAddStr_s;
	CString UpdateResetVector;
	CString VersionStr;
	CString ResetVectorDataBackupStr;
	int qCharOffset;
	int ResetVectorDataoffset;
	int addOffset_Init;
	int addOffset;
	int addlength;

	BOOL bUpdateResetVector = FALSE;

	UpdateResetVector.Format("@%04X", APP_RESET_ADDRESS);
	RsetVectorAddStr.Format("@%04X", RESET_VECTOR_ADDRESS);
	RsetVectorAddStr_s.Format("@%04x", RESET_VECTOR_ADDRESS);
	VersionStr.Format("@%04X", FOTA_BASE_IMAGE_VERSION_ADDRESS);

	if (pTargetBaseFileBuf == NULL)
	{
		AfxMessageBox("Base File is not opened!", MB_ICONERROR);
		return FALSE;
	}

	BaseImgOffsetArr.RemoveAll();
	BaseImgLengthArr.RemoveAll();
	offset = 0;
	while (1)
	{
		offset = BaseFileStr.Find("@", offset);
		if (offset == -1)
			break;

		if (strncmp(RsetVectorAddStr, BaseFileStr.Mid(offset, 5), 5) == 0 || strncmp(RsetVectorAddStr_s, BaseFileStr.Mid(offset, 5), 5) == 0)
		{
			BaseFileStr.SetAt(offset + 1, UpdateResetVector.GetAt(1));
			BaseFileStr.SetAt(offset + 2, UpdateResetVector.GetAt(2));
			BaseFileStr.SetAt(offset + 3, UpdateResetVector.GetAt(3));
			BaseFileStr.SetAt(offset + 4, UpdateResetVector.GetAt(4));
			bUpdateResetVector = TRUE;
		}
		else if (strncmp(VersionStr, BaseFileStr.Mid(offset, 5), 5) == 0)
		{
			Str2Hex(BaseVersionArr, BaseFileStr.Mid(offset+7, 5));
			VersionStr.Format("%02X%02X", BaseVersionArr[1], BaseVersionArr[0]);
			mEditBaseVer.SetWindowText(VersionStr);
		}

		BaseImgOffsetArr.Add(offset);
		offset++;
		if (offset >= basefileSize || bUpdateResetVector)
			break;

	}
	if (BaseImgOffsetArr.GetCount() <= 1)
	{
		AfxMessageBox(_T("@ is not found! in Base Image File"), MB_ICONERROR);
		return FALSE;
	}

	for (i = 0; i < BaseImgOffsetArr.GetCount() - 1; i++)
	{
		SubLen = BaseImgOffsetArr.GetAt(i + 1) - BaseImgOffsetArr.GetAt(i);
		BaseImgLengthArr.Add(SubLen);
	}
	if (bUpdateResetVector)
	{
		qCharOffset = BaseFileStr.Find("q", BaseImgOffsetArr.GetAt(BaseImgOffsetArr.GetCount() - 1));

		SubLen = qCharOffset - BaseImgOffsetArr.GetAt(BaseImgOffsetArr.GetCount() - 1);

		BaseImgLengthArr.Add(SubLen);
	}
#if 1
	else //@FFFE를 못찾은 경우
	{
		qCharOffset = BaseFileStr.Find("q", BaseImgOffsetArr.GetAt(BaseImgOffsetArr.GetCount() - 1));

		if (BaseFileStr.GetAt(qCharOffset - 3) == ' ')
			ResetVectorDataoffset = qCharOffset - 8;// 30 30 20 37 44 20 0d 0a
		else
			ResetVectorDataoffset = qCharOffset - 7;// 30 30 20 37 44 0d 0a

		ResetVectorDataBackupStr = BaseFileStr.Mid(ResetVectorDataoffset, 5);

		BaseFileStr.SetAt(ResetVectorDataoffset, '\r');
		BaseFileStr.SetAt(ResetVectorDataoffset + 1, '\n');
		SubLen = ResetVectorDataoffset - BaseImgOffsetArr.GetAt(BaseImgOffsetArr.GetCount() - 1);

		BaseImgLengthArr.Add(SubLen);

		addOffset = addOffset_Init = ResetVectorDataoffset + 2;
#if 0
		CStrTemp = UpdateResetVector + "\r\n" + ResetVectorDataBackupStr + "\r\n";
		//CStrTemp += "\r\n";
		//CStrTemp += ResetVectorDataBackupStr;
		//CStrTemp += "\r\n";
		addlength = CStrTemp.GetLength();
		AppImgStr.Append(CStrTemp);
		if (addOffset + addOffset < AppImgStr.GetLength())
			AppImgStr.Insert(addOffset, CStrTemp);
		else
		{
			AfxMessageBox("App Reset Vector is not Added!!", MB_ICONERROR);
			return FALSE;
		}

#else
		BaseFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(0));  // @4782를 추가하고..
		BaseFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(1));
		BaseFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(2));
		BaseFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(3));
		BaseFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(4));
		BaseFileStr.SetAt(addOffset++, '\r');
		BaseFileStr.SetAt(addOffset++, '\n');
		BaseFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(0));  //BootImage의 FFFE에 저장된 데이터를 추가한다. 즉 최종적으로 @4782 \r\n 00 7D 정도가 되겠다.
		BaseFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(1));
		BaseFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(2));
		BaseFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(3));
		BaseFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(4));
		BaseFileStr.SetAt(addOffset++, '\r');
		BaseFileStr.SetAt(addOffset++, '\n');

		addlength = addOffset - addOffset_Init;
#endif
		BaseImgOffsetArr.Add(addOffset_Init);
		BaseImgLengthArr.Add(addlength);
	}
#endif
	BaseImgAddressInfo.RemoveAll();
	for (i = 0; i < BaseImgOffsetArr.GetCount(); i++)
	{
		AddressInfoTemp.offset = BaseImgOffsetArr.GetAt(i)+7;
		AddressInfoTemp.length = BaseImgLengthArr.GetAt(i)-7;
		Str2Hex(TempAddress, BaseFileStr.Mid(BaseImgOffsetArr.GetAt(i) + 1, 4));
		AddressInfoTemp.address = (TempAddress[0] << 8) + TempAddress[1];
		BaseImgAddressInfo.Add(AddressInfoTemp);
	}
	QSortCArray(BaseImgAddressInfo, CompareAddressIncrease);
	
	for (i = 0; i < BaseImgAddressInfo.GetCount(); i++)
	{
		if (BaseImgAddressInfo.GetAt(i).address == APP_RESET_ADDRESS)
		{
			Str2Hex((unsigned char*)&BaseAppRstVector, BaseFileStr.Mid(BaseImgAddressInfo.GetAt(i).offset, BaseImgAddressInfo.GetAt(i).length));
			break;
		}
	}
	return TRUE;
}

BOOL CDhDiffGeneratorDlg::ProcessLenghArraryNew()
{
	int offset;
	int i;
	int SubLen;
	unsigned char TempAddress[2] = { 0, };
	AddressInfoType AddressInfoTemp;
	CString RsetVectorAddStr;
	CString RsetVectorAddStr_s;
	CString VersionStr;
	CString UpdateResetVector;
	CString ResetVectorDataBackupStr;
	int qCharOffset;
	int ResetVectorDataoffset;
	int addOffset_Init;
	int addOffset;
	int addlength;

	BOOL bUpdateResetVector = FALSE;

	UpdateResetVector.Format("@%04X", APP_RESET_ADDRESS);
	RsetVectorAddStr.Format("@%04X", RESET_VECTOR_ADDRESS);
	RsetVectorAddStr_s.Format("@%04x", RESET_VECTOR_ADDRESS);

	VersionStr.Format("@%04X", FOTA_BASE_IMAGE_VERSION_ADDRESS);

	if (pTargetFileBuf == NULL)
	{
		AfxMessageBox("App File is not opened!", MB_ICONERROR);
		return FALSE;
	}

	NewImgOffsetArr.RemoveAll();
	NewImgLengthArr.RemoveAll();
	offset = 0;
	while (1)
	{
		offset = NewFileStr.Find("@", offset);
		if (offset == -1)
			break;

		if (strncmp(RsetVectorAddStr, NewFileStr.Mid(offset, 5), 5) == 0 || strncmp(RsetVectorAddStr_s, NewFileStr.Mid(offset, 5), 5) == 0)
		{
			NewFileStr.SetAt(offset + 1, UpdateResetVector.GetAt(1));
			NewFileStr.SetAt(offset + 2, UpdateResetVector.GetAt(2));
			NewFileStr.SetAt(offset + 3, UpdateResetVector.GetAt(3));
			NewFileStr.SetAt(offset + 4, UpdateResetVector.GetAt(4));
			bUpdateResetVector = TRUE;
		}
		else if (strncmp(VersionStr, NewFileStr.Mid(offset, 5), 5) == 0)
		{
			Str2Hex(NewVersionArr, NewFileStr.Mid(offset + 7, 5));
			NewVersionStr.Format("%02X%02X", NewVersionArr[1], NewVersionArr[0]);
			mEditNewVer.SetWindowText(NewVersionStr);
		}

		NewImgOffsetArr.Add(offset);
		offset++;
		if (offset >= newfileSize || bUpdateResetVector)
			break;

	}
	if (NewImgOffsetArr.GetCount() <= 1)
	{
		AfxMessageBox(_T("@ is not found! in APP File"), MB_ICONERROR);
		return FALSE;
	}

	for (i = 0; i < NewImgOffsetArr.GetCount() - 1; i++)
	{
		SubLen = NewImgOffsetArr.GetAt(i + 1) - NewImgOffsetArr.GetAt(i);
		NewImgLengthArr.Add(SubLen);
	}
	if (bUpdateResetVector)
	{
		qCharOffset = NewFileStr.Find("q", NewImgOffsetArr.GetAt(NewImgOffsetArr.GetCount() - 1));
		SubLen = qCharOffset - NewImgOffsetArr.GetAt(NewImgOffsetArr.GetCount() - 1);
		NewImgLengthArr.Add(SubLen);
	}
#if 1
	else //@FFFE를 못찾은 경우
	{
		qCharOffset = NewFileStr.Find("q", NewImgOffsetArr.GetAt(NewImgOffsetArr.GetCount() - 1));

		if (NewFileStr.GetAt(qCharOffset - 3) == ' ')
			ResetVectorDataoffset = qCharOffset - 8;// 30 30 20 37 44 20 0d 0a
		else
			ResetVectorDataoffset = qCharOffset - 7;// 30 30 20 37 44 0d 0a

		ResetVectorDataBackupStr = NewFileStr.Mid(ResetVectorDataoffset, 5);

		NewFileStr.SetAt(ResetVectorDataoffset, '\r');
		NewFileStr.SetAt(ResetVectorDataoffset + 1, '\n');

		SubLen = ResetVectorDataoffset - NewImgOffsetArr.GetAt(NewImgOffsetArr.GetCount() - 1);

		NewImgLengthArr.Add(SubLen);

		addOffset = addOffset_Init = ResetVectorDataoffset + 2;
#if 0
		CStrTemp = UpdateResetVector + "\r\n" + ResetVectorDataBackupStr + "\r\n";
		//CStrTemp += "\r\n";
		//CStrTemp += ResetVectorDataBackupStr;
		//CStrTemp += "\r\n";
		addlength = CStrTemp.GetLength();
		AppImgStr.Append(CStrTemp);
		if (addOffset + addOffset < AppImgStr.GetLength())
			AppImgStr.Insert(addOffset, CStrTemp);
		else
		{
			AfxMessageBox("App Reset Vector is not Added!!", MB_ICONERROR);
			return FALSE;
		}

#else
		NewFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(0));  // @4402를 추가하고..
		NewFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(1));
		NewFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(2));
		NewFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(3));
		NewFileStr.SetAt(addOffset++, UpdateResetVector.GetAt(4));
		NewFileStr.SetAt(addOffset++, '\r');
		NewFileStr.SetAt(addOffset++, '\n');
		NewFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(0));  //
		NewFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(1));
		NewFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(2));
		NewFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(3));
		NewFileStr.SetAt(addOffset++, ResetVectorDataBackupStr.GetAt(4));
		NewFileStr.SetAt(addOffset++, '\r');
		NewFileStr.SetAt(addOffset++, '\n');

		addlength = addOffset - addOffset_Init;
#endif
		NewImgOffsetArr.Add(addOffset_Init);
		NewImgLengthArr.Add(addlength);
	}
#endif

	NewImgAddressInfo.RemoveAll();
	for (i = 0; i < NewImgOffsetArr.GetCount(); i++)
	{
		AddressInfoTemp.offset = NewImgOffsetArr.GetAt(i) + 7;
		AddressInfoTemp.length = NewImgLengthArr.GetAt(i) - 7;
		Str2Hex(TempAddress, NewFileStr.Mid(NewImgOffsetArr.GetAt(i) + 1, 4));
		AddressInfoTemp.address = (TempAddress[0] << 8) + TempAddress[1];

		NewImgAddressInfo.Add(AddressInfoTemp);
	}
	QSortCArray(NewImgAddressInfo, CompareAddressIncrease);

	for (i = 0; i < NewImgAddressInfo.GetCount(); i++)
	{
		if (NewImgAddressInfo.GetAt(i).address == APP_RESET_ADDRESS)
		{
			Str2Hex((unsigned char*)&NewAppRstVector, NewFileStr.Mid(NewImgAddressInfo.GetAt(i).offset, NewImgAddressInfo.GetAt(i).length));
			break;
		}
	}



	return TRUE;
}

void CDhDiffGeneratorDlg::OnBnClickedButtonClean()
{
	// TODO: Add your control notification handler code here
	mEditBaseImagePath.SetWindowText("");
	mEditNewImagePath.SetWindowText("");
	mEditBaseFile.SetData(0x00, 0);
	mEditNewFile.SetData(0x00, 0);
	mEditHexDiff.SetData(0x00, 0);
	mStrBasePath.Empty();
	mStrNewPath.Empty();

#ifdef FULL_PACKGE_GENERAGE
	mEditHexFull.SetData(NULL, 0);
#endif
	mTabCtrl.SetCurSel(0);
	mEditBaseFile.ShowWindow(SW_SHOW);
	mEditNewFile.ShowWindow(SW_HIDE);
	mEditHexDiff.ShowWindow(SW_HIDE);

	if (pBaseBinBuf)
	{
		delete pBaseBinBuf;
		pBaseBinBuf = NULL;
	}
	if (pBaseBinVectorBuf)
	{
		delete pBaseBinVectorBuf;
		pBaseBinVectorBuf = NULL;
	}
	if (pNewBinBuf)
	{
		delete pNewBinBuf;
		pNewBinBuf = NULL;
	}
	if (pNewBinVectorBuf)
	{
		delete pNewBinVectorBuf;
		pNewBinVectorBuf = NULL;
	}

	if (pTargetShiftBuf)
	{
		delete pTargetShiftBuf;
		pTargetShiftBuf = NULL;
	}
	if (pTargetFragBuf)
	{
		delete pTargetFragBuf;
		pTargetFragBuf = NULL;
	}
	if (pTargetOutputBuf)
	{
		delete pTargetOutputBuf;
		pTargetOutputBuf = NULL;
	}

	if (pTargetFileBuf)
	{
		delete pTargetFileBuf;
		pTargetFileBuf = NULL;
	}

	if (pTargetBaseFileBuf)
	{
		delete pTargetBaseFileBuf;
		pTargetBaseFileBuf = NULL;
	}

	if (pFont)
	{
		delete pFont;
		pFont = NULL;
	}

}


void CDhDiffGeneratorDlg::ConvertTiImg2BinImgBase()
{
	int i;
	int newimgoffset = 0;
	int baseimgoffset = 0;
	unsigned char TempAddress[2] = { 0 };
	unsigned int address;
	unsigned int WrAddress;
	unsigned int WrVectorAddress;
	BOOL bGetVer = FALSE;


	basebin_len = 0;
	baseVectorbin_len = 0;

	WrAddress = APP_START_ADDRESS;
	WrVectorAddress = VECTOR_START_ADDRESS;

	for (i = 0; i < BaseImgAddressInfo.GetCount(); i++)
	{
		address = BaseImgAddressInfo.GetAt(i).address;
		if (address >= APP_START_ADDRESS && address <= APP_END_ADDRESS)
		{
			if (WrAddress < address)
			{
				memset(pBaseBinBuf + basebin_len, 0xFF, address - WrAddress);
				basebin_len += (address - WrAddress);
			}
			else if (WrAddress > address)
			{
				AfxMessageBox("Base hex creating was failed", MB_ICONERROR);
				return;
			}
			basebin_len += Str2Hex(pBaseBinBuf + basebin_len, BaseFileStr.Mid(BaseImgAddressInfo.GetAt(i).offset, BaseImgAddressInfo.GetAt(i).length));
			WrAddress = APP_START_ADDRESS + basebin_len;
		}
		else if (address >= VECTOR_START_ADDRESS && address <= VECTOR_END_ADDRESS)
		{
			if (WrVectorAddress < address)
			{
				memset(pBaseBinVectorBuf + baseVectorbin_len, 0xFF, address - WrVectorAddress);
				baseVectorbin_len += (address - WrVectorAddress);
			}
			else if (WrVectorAddress > address)
			{
				AfxMessageBox("Base hex creating was failed", MB_ICONERROR);
				return;
			}
			baseVectorbin_len += Str2Hex(pBaseBinVectorBuf + baseVectorbin_len, BaseFileStr.Mid(BaseImgAddressInfo.GetAt(i).offset, BaseImgAddressInfo.GetAt(i).length));
			WrVectorAddress = VECTOR_START_ADDRESS + baseVectorbin_len;
		}
	}
		
	if (mCreateBinImage.GetCheck())
	{
		CFile cf;
		CString BinFileNameStr;
		int NameLen;
		NameLen = mStrBasePath.ReverseFind('.');
		BinFileNameStr = mStrBasePath.Left(NameLen) + ".bin";
		if (!cf.Open(BinFileNameStr, CFile::modeCreate | CFile::modeWrite))
		{
			AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
			return;
		}
		cf.Write(pBaseBinBuf, basebin_len);
		cf.Close();

		BinFileNameStr = mStrBasePath.Left(NameLen) + "_Vector.bin";
		if (!cf.Open(BinFileNameStr, CFile::modeCreate | CFile::modeWrite))
		{
			AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
			return;
		}
		cf.Write(pBaseBinVectorBuf, baseVectorbin_len);
		cf.Close();
	}
}

void CDhDiffGeneratorDlg::ConvertTiImg2BinImgNew()
{
	int i;
	int newimgoffset = 0;
	int baseimgoffset = 0;
	unsigned char TempAddress[2] = { 0 };
	unsigned int address;
	unsigned int WrAddress;
	unsigned int WrVectorAddress;
	BOOL bGetVer = FALSE;



	newbin_len = 0;
	newVectorbin_len = 0;

	WrAddress = APP_START_ADDRESS;
	WrVectorAddress = VECTOR_START_ADDRESS;
	for (i = 0; i< NewImgAddressInfo.GetCount(); i++)
	{
		address = NewImgAddressInfo.GetAt(i).address;
		if (address >= APP_START_ADDRESS && address <= APP_END_ADDRESS)
		{
			if (WrAddress < address)
			{
				memset(pNewBinBuf + newbin_len, 0xFF, address - WrAddress);
				newbin_len += (address - WrAddress);
			}
			else if (WrAddress > address)
			{
				AfxMessageBox("New hex creating was failed", MB_ICONERROR);
				return;
			}
			newbin_len += Str2Hex(pNewBinBuf + newbin_len, NewFileStr.Mid(NewImgAddressInfo.GetAt(i).offset, NewImgAddressInfo.GetAt(i).length));
			WrAddress = APP_START_ADDRESS + newbin_len;
		}
		else if (address >= VECTOR_START_ADDRESS && address <= VECTOR_END_ADDRESS)
		{
			if (WrVectorAddress < address)
			{
				memset(pNewBinVectorBuf + newVectorbin_len, 0xFF, address - WrVectorAddress);
				newVectorbin_len += (address - WrVectorAddress);
			}
			else if (WrVectorAddress > address)
			{
				AfxMessageBox("New hex creating was failed", MB_ICONERROR);
				return;
			}
			newVectorbin_len += Str2Hex(pNewBinVectorBuf + newVectorbin_len, NewFileStr.Mid(NewImgAddressInfo.GetAt(i).offset, NewImgAddressInfo.GetAt(i).length));
			WrVectorAddress = VECTOR_START_ADDRESS + newVectorbin_len;
		}
	}
	if (mCreateBinImage.GetCheck())
	{
		CFile cf;
		CString BinFileNameStr;
		int NameLen;
		
		NameLen = mStrNewPath.ReverseFind('.');
		BinFileNameStr = mStrNewPath.Left(NameLen) + ".bin";

		if (!cf.Open(BinFileNameStr, CFile::modeCreate | CFile::modeWrite))
		{
			AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
			return;
		}
		cf.Write(pNewBinBuf, newbin_len);
		cf.Close();

		BinFileNameStr = mStrNewPath.Left(NameLen) + "_Vector.bin";
		if (!cf.Open(BinFileNameStr, CFile::modeCreate | CFile::modeWrite))
		{
			AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
			return;
		}
		cf.Write(pNewBinVectorBuf, newVectorbin_len);
		cf.Close();
	}
}



void CDhDiffGeneratorDlg::OnBnClickedCheckSaveDebugInfo()
{
	// TODO: Add your control notification handler code here
	DhDiffInstance.SetDebugInfoFileOut(mCheckSaveDebugInfo.GetCheck());
}


template<class T> void CDhDiffGeneratorDlg::QSortCArray(T& t, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	if (t.GetSize() <= 0)
	{
		return;
	}

	qsort(t.GetData(), t.GetSize(), sizeof(t[0]), compare);
}

void CDhDiffGeneratorDlg::OnBnClickedCheckTiTxtOutput()
{
	// TODO: Add your control notification handler code here
	if(mCheckTiTxtOutPut.GetCheck())
		mEditTiTxtOutAdd.EnableWindow(TRUE);
	else
		mEditTiTxtOutAdd.EnableWindow(FALSE);
}



void CDhDiffGeneratorDlg::SaveTiTxtOutputFile(unsigned char * pBuf, int len)
{
	CString StrUp;
	CString DownAddStr;
	CString StrTemp;
	int address;
	int offset;
	int i;
	CFile cf;
	CString TiTxtOutputfilename;

	mEditTiTxtOutAdd.GetWindowText(DownAddStr);
	
	address = strtol((char*)DownAddStr.GetBuffer(0), NULL, 16);
	StrUp.Format(_T("@%04X\r\n"), address & 0x1FFFF);
	i = 0;
	while (1)
	{
		StrTemp.Format(_T("%02X"), pBuf[i] & 0xFF);
		StrUp += StrTemp;
		i++;
		if (i >= len)
			break;
		if ((i & 0x0000000F) == 0)
			StrUp += "\r\n";
		else
			StrUp += " ";
	}
	if ((i & 0x0000000F) == 0)
		StrUp += "\r\nq\r\n";
	else
		StrUp += " \r\nq\r\n";

	offset = Packageoutputfilename.ReverseFind('.');
	TiTxtOutputfilename = Packageoutputfilename.Left(offset) + ".txt";

	if (!cf.Open(TiTxtOutputfilename, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return;
	}
	cf.Write(StrUp, StrUp.GetLength());
	cf.Close();
}

void CDhDiffGeneratorDlg::OnBnClickedCheckTiImage()
{
	// TODO: Add your control notification handler code here
	if (mCheckTiImg.GetCheck())
		mCreateBinImage.EnableWindow(TRUE);
	else
		mCreateBinImage.EnableWindow(FALSE);
}

