#pragma once
#include "afxwin.h"
#include "afxcmn.h"


#define MAX_MISMATCH_CNT	(sizeof(short)+1)
#define MINIMUN_MATCH_CNT	(sizeof(short)+sizeof(short)+1)    // Fragment Data 보다는 커야 한다..
#define FRAG_DATA_HEAD_LEN	  (sizeof(short)+sizeof(short))//( (unsigned int) &( ((DataFragType *) 0)->DataArr ) ) 
#define MINIMUM_DISTANCE_FRAG_DATA	(unsigned short)(sizeof(short)+sizeof(short)+1)
#define BASE_IMG_WINDOW_SIZE	(MINIMUM_DISTANCE_FRAG_DATA + MAX_MISMATCH_CNT)


#pragma pack(1)

typedef struct DataFragTypeOneByte
{
	DataFragTypeOneByte *pNext;
	unsigned short Address;
	unsigned short len;
	//unsigned char Data[MINIMUN_MATCH_CNT];
	unsigned char *pData;
}DataFragTypeOneByte;

typedef struct
{
	unsigned short Address;
	unsigned short Length;
	unsigned char DataArr[1];
}DataFragType;

typedef struct
{
	unsigned short Address;
	unsigned short Offset;
	unsigned short Length;
}DataDiffType;

#pragma pack()

typedef struct MatachedDataType
{
	MatachedDataType *pNext;
	unsigned short TargetOffset;
	unsigned short SourceOffset;
	unsigned short MatchedLength;
	unsigned short AdjustedLen;
	short Score;
	MatachedDataType *pSub;
	int SubItemCnt;
	DataFragTypeOneByte *pDataFragHead;
	unsigned short FragDataCnt;
	unsigned short FragDataLength;
}MatachedDataType;


class DhDiffLib
{
public:
	DhDiffLib();
	~DhDiffLib();
	void GenerateDiffPackage();
	BOOL SetData(unsigned char* BaseBuf, unsigned short basefileSize, unsigned char* NewBuf, unsigned short newfileSize);
	unsigned char *GetDiffPackageBuf();
	unsigned short GetDiffPackageBufLen();
	BOOL SaveDiffPackage(char* PathStr);
	void SetDebugInfoFileOut(BOOL set);
	void SetBZipCompress(BOOL set);
private:

	unsigned char *pBaseBinBuf;
	unsigned char *pNewBinBuf;

	unsigned short basebin_len;
	unsigned short newbin_len;

	void my_memfind();

	MatachedDataType* pMatchedItemArrPullList;
	MatachedDataType* pMatchedItemArrPushList;
	MatachedDataType* pMatchedItemArrStayList;

	int CalCulateScoreItem(MatachedDataType *pMatchedData);
	void CalculateScoreAndSelectMaxScore(MatachedDataType* pMatchedData);
	void ReleaseSubItemList(MatachedDataType* pMatchedItem);
	void CalculateOverLappedArea(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList);
	void SaveUpdatePackageItems();
	void SaveDiffPackageItems();
	unsigned short DiffDataLen;
	unsigned short UpdateDataLen;
	unsigned short PackageDataLen;


	unsigned char* pDiffOutPut;
	DataFragType *pDataFrag;
	DataDiffType *pDataDiff;
	MatachedDataType* selection_sort_linked_list(MatachedDataType *head, int(__cdecl *compare)(const void *elem1, const void *elem2));
	MatachedDataType* insertion_sort_linked_list(MatachedDataType* head, int(__cdecl *compare)(const void *elem1, const void *elem2));
	MatachedDataType* MatchedItemArrCombine(MatachedDataType* pBase, MatachedDataType* pAdd);
	void SaveDebugInfo(int index);
	BOOL bBebugInfoFileOut;
	BOOL bUseBzCompress;
};

