#pragma once

/*
This fils impelmented Dhdiff generage algorithm
Creator: innobase@lginnotek.com
V1.0 : 2017.11.21 first create

*/

#define DATA_TYPE unsigned short
#define MAX_FILE_SIZE 0xFFFF

#ifndef _OFF_T_DEFINED
#define _OFF_T_DEFINED

typedef int _off_t; // file offset value

#if (defined _CRT_DECLARE_NONSTDC_NAMES && _CRT_DECLARE_NONSTDC_NAMES) || (!defined _CRT_DECLARE_NONSTDC_NAMES && !__STDC__)
typedef _off_t off_t;
#endif
#endif


#ifndef boolean
typedef unsigned char boolean;
#endif

#ifndef u_char
typedef unsigned char   u_char;
#endif

#define MIN(x,y) (((x)<(y)) ? (x) : (y))

#pragma pack(1)
typedef struct
{
	DATA_TYPE Address;
	DATA_TYPE Length;
	unsigned char DataArr[1];
}DataFragSaveType;

typedef struct
{
	DATA_TYPE Address;
	unsigned char DataArr[1];
}DataFragSaveOneByteType;

typedef struct
{
	DATA_TYPE Address;
	DATA_TYPE Offset;
	DATA_TYPE Length;
}DataShiftSaveType;

#pragma pack()
typedef struct DataFragLinkType
{
	DataFragLinkType *pNext;
	DATA_TYPE Address;
	DATA_TYPE len;
	unsigned char *pData;
}DataFragLinkType;

typedef struct MatachedDataType
{
	MatachedDataType *pNext;
	DATA_TYPE TargetOffset;
	DATA_TYPE SourceOffset;
	DATA_TYPE MatchedLength;
	DATA_TYPE OriginalLen;
	int Score;
	MatachedDataType *pSub;
	DATA_TYPE SubItemCnt;
	DataFragLinkType *pDataFragHead;
	DATA_TYPE FragDataCnt;
	DATA_TYPE FragDataLength;
}MatachedDataType;

typedef enum
{
	PULL_OPERATION_PREFERRED = 0,
	PUSH_OPERATION_PREFERRED = 1
}PrefferedOperationEnum;

class DhDiffLib
{
public:
	DhDiffLib();
	~DhDiffLib();
	void GenerateDiffPackage(void(__cdecl *progressfunc)(int percent), int Bias = 0);
	boolean SetData(char* basefilename, char* newfilename);
	boolean SetData(unsigned char* BaseBuf, unsigned int basefileSize, unsigned char* NewBuf, unsigned int newfileSize);
	unsigned char *GetDiffPackageBuf();
	DATA_TYPE GetDiffPackageBufLen();
	boolean SaveDiffPackage(char* PathStr);
	void SetDebugInfoFileOut(boolean set);
	void SetDebugInfoFilePath(char* pathStr);
	void SetSuffixArrayAlgorithm(boolean set);
	void SetBZipCompress(boolean set);
	boolean SaveFile(char* PathStr, unsigned char *pBuf, int len);
	unsigned char* GetShiftDataPtr();
	int GetShiftDataLen();
	unsigned char* GetFragDataPtr();
	int GetFragDataLen();
	void SetPreffredOperation(PrefferedOperationEnum PrefOprt);

private:

	unsigned char *pBaseBinBuf;
	unsigned char *pNewBinBuf;

	DATA_TYPE basebin_len;
	DATA_TYPE newbin_len;

	void my_memfind(void(__cdecl *progressfunc)(int percent));

	MatachedDataType* pMatchedItemArrPullList;
	MatachedDataType* pMatchedItemArrPushList;
	MatachedDataType* pMatchedItemArrStayList;

	int CalCulateScoreItem(MatachedDataType *pMatchedData);
	void CalculateScoreAndSelectMaxScore(MatachedDataType* pMatchedData);
	void ReleaseSubItemList(MatachedDataType* pMatchedItem);
	MatachedDataType* DeleteOverlappedList(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList);
	MatachedDataType* CalculateOverLappedArea(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList);
	void SaveUpdatePackageItems(int Bias = 0);
	void SaveDiffPackageItems(int Bias = 0);
	DATA_TYPE ShiftDataLen;
	DATA_TYPE FragDataLen;
	DATA_TYPE PackageDataLen;

	unsigned char* pDiffOutPut;
	DataFragSaveType *pDataFrag;
	DataShiftSaveType *pDataDiff;

	unsigned char* pOneFragDataBuf;
	DataFragSaveOneByteType *pDataFragOneByte;
	
	MatachedDataType* selection_sort_linked_list(MatachedDataType *head, int(__cdecl *compare)(const void *elem1, const void *elem2));
	MatachedDataType* insertion_sort_linked_list(MatachedDataType* head, int(__cdecl *compare)(const void *elem1, const void *elem2));
	MatachedDataType* SortedMerge(MatachedDataType* a, MatachedDataType* b, int(__cdecl *compare)(const void *elem1, const void *elem2));
	void FrontBackSplit(MatachedDataType* source, MatachedDataType** frontRef, MatachedDataType** backRef);
	void merge_sort_linked_list(MatachedDataType** headRef, int(__cdecl *compare)(const void *elem1, const void *elem2));
	


	MatachedDataType* MatchedItemArrCombine(MatachedDataType* pBase, MatachedDataType* pAdd);
	void SaveDebugInfo(char* sPostFix, char bSaveAll = 1);
	boolean bBebugInfoFileOut;
	boolean bUseBzCompress;
	boolean bUseSuffixArrayAlgorithm;

	void err(char a, char* format, char* param);
	void err(char a, char* format);
	template<class T> void QSortCArray(T& t, int(__cdecl *compare)(const void *elem1, const void *elem2));
	boolean bFileBufMemoryAlloc;

	unsigned char* pShiftData;
	unsigned char* pFragData;
	char DebugFilePath[256];
	int DebugFilePathLen;

	
	void split(off_t *I, off_t *V, off_t start, off_t len, off_t h);
	void qsufsort(off_t *I, off_t *V, u_char *old, off_t oldsize);
	off_t matchlen(u_char *old, off_t oldsize, u_char *pnew, off_t newbin_len);
	off_t search(off_t *I, u_char *old, off_t oldsize, u_char *pnew, off_t newbin_len, off_t st, off_t en, off_t *pos);
	void offtout(off_t x, u_char *buf);
	void bsdiff_find(void(__cdecl *progressfunc)(int percent));
	int PullShifDataCnt;
	int PushShifDataCnt;
	int ShifDataCoveredLen;
	int TotalScore;
	int FragDataTotCnt;
	PrefferedOperationEnum mPreferredOprt;
};

