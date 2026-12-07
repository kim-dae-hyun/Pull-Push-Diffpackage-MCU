
// DhDiffGeneratorDlg.h : header file
//

#pragma once
#include "afxwin.h"
#include "CRCLib.h"
#include "HexEdit.h"
#include "afxcmn.h"

#include "DhDiffLib\DhDiffLib.h"
#include "CRCLib.h"
#include "FotaAddressDef.h"


#define MAX_FILE_SIZE 0xFFFF


typedef struct
{
	int offset;
	int address;
	int length;
}AddressInfoType;

// CDhDiffGeneratorDlg dialog
class CDhDiffGeneratorDlg : public CDialogEx
{
// Construction
public:
	CDhDiffGeneratorDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DhDiffGenerator_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	CFont* pFont;
	afx_msg void OnBnClickedButtonOpenNew();
	CEdit mEditNewImagePath;
	CString mStrBasePath;
	CString mStrNewPath;
	BOOL ConvertOrgImg2FullPackageFotaImg();
	char *pTargetFileBuf;
	char *pTargetBaseFileBuf;
	char *pCompressedTargetFileBuf;
	int TargetLen;
	virtual BOOL DestroyWindow();
	afx_msg void OnBnClickedButtonConvert();
	DataFragSaveType *pDataFrag;
	DataShiftSaveType *pDataDiff;
	int Str2Hex(unsigned char* pDiffOutPut, CString  InputStr);
	int Str2Hex(unsigned char* pDiffOutPut, unsigned char* pInput, int len);
	CCRCLib crclib;
	CString NewFileStr;
	CString BaseFileStr;
	CString MergedStr;
	int basefileSize;
	int newfileSize;
	CHexEdit mEditBaseFile;
	CHexEdit mEditNewFile;
	CHexEdit mEditHexDiff;
	CHexEdit mEditHexFull;
	CEdit *m_pCurrTab;

	CArray<int, int&> BaseImgOffsetArr;
	CArray<int, int&> BaseImgVectorOffsetArr;

	CArray<int, int&> BaseImgLengthArr;
	CArray<int, int&> BaseImgVectorLengthArr;

	CArray<int, int&> NewImgOffsetArr;
	CArray<int, int&> NewImgLengthArr;

	CArray<int, int&> NewImgVectorOffsetArr;
	CArray<int, int&> NewImgVectorLengthArr;


	CArray<AddressInfoType, AddressInfoType&> BaseImgAddressInfo;
	CArray<AddressInfoType, AddressInfoType&> NewImgAddressInfo;

	template<class T> void QSortCArray(T& t, int(__cdecl *compare)(const void *elem1, const void *elem2));

	CTabCtrl mTabCtrl;
	afx_msg void OnSelchangeTabEdit(NMHDR *pNMHDR, LRESULT *pResult);
	CEdit mEditBaseImagePath;
	afx_msg void OnBnClickedButtonOpenBase();
	BOOL ProcessLenghArraryBase();
	BOOL ProcessLenghArraryNew();

	afx_msg void OnBnClickedButtonClean();


	unsigned char *pBaseBinBuf;
	unsigned char *pBaseBinVectorBuf;

	unsigned char *pNewBinBuf;
	unsigned char *pNewBinVectorBuf;

	unsigned char *pTargetShiftBuf;
	unsigned char *pTargetFragBuf;


	unsigned char *pTargetOutputBuf;
	FotaImagHeaderType *pTargetOutputHeader;
	unsigned char *pTargetOutputData;

	int TargetOutputLen;


	int basebin_len;
	int baseVectorbin_len;

	int newbin_len;
	int newVectorbin_len;

	CButton mCheckTiImg;
	void ConvertTiImg2BinImgBase();
	void ConvertTiImg2BinImgNew();
	DhDiffLib DhDiffInstance;
	BOOL bUseBzLib;
//	CButton mCheckBzCompress;
	CButton mCheckSaveDebugInfo;
	afx_msg void OnBnClickedCheckSaveDebugInfo();
	CCRCLib CRCInstance;
	CEdit mEditNewVer;
	CEdit mEditBaseVer;

	unsigned char BaseVersionArr[4];
	unsigned char NewVersionArr[4];
	CString BaseVersionStr;
	CString NewVersionStr;


	CButton mCheckUseSuffixArray;
	CButton mCheckTiTxtOutPut;
	CEdit mEditTiTxtOutAdd;
	afx_msg void OnBnClickedCheckTiTxtOutput();
	void SaveTiTxtOutputFile(unsigned char * pBuf, int len);
	CString Packageoutputfilename;
	CButton mCreateBinImage;
	afx_msg void OnBnClickedCheckTiImage();
	CButton mRadioPullPrefer;
	unsigned short BaseAppRstVector;
	unsigned short NewAppRstVector;
};
