#pragma once

#define BASE_ADDRESS					0x4400
#define FOTA_PROCESS_ADDDRESS_START		0xFC00
#define FOTA_PROCESS_ADDDRESS_END		0xFF7F
#define FOTA_WRITE_ADDRESS  0xA000
#define RESET_VECTOR  0xFFFE
#define APP_RESET_VECTOR  0x1900
#define FOTA_IMAGE_MAX_SIZE  0x5C00
#define BASE_IMG_WINDOW_SIZE	6
#define DIFF_PACKET_SIZE	6
#define MAX_MISMATCH_CNT	3
#define MINIMUN_MATCH_CNT	5    // Fragment Data 보다는 커야 한다..
#define FRAG_DATA_HEAD_LEN	  4//( (unsigned int) &( ((DataFragType *) 0)->DataArr ) ) 
#define MINIMUM_DISTANCE_FRAG_DATA	5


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
	unsigned short Length;
	unsigned char *pData;
}DataFragListType;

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
	unsigned int AdjustedLen;
	int Score;
	MatachedDataType *pSub;
	int SubItemCnt;
	DataFragTypeOneByte *pDataFragHead;
	int FragDataCnt;
	int FragDataLength;
}MatachedDataType;

typedef struct
{
	unsigned short startAdd;
	unsigned short EndAdd;
}SkipAreaType;

class DhDiffLib
{
public:
	DhDiffLib();
	~DhDiffLib();
	void GenerateDiffPackage();
	BOOL SetData(CString BaseFileStr, int basefileSize, CString NewFileStr, int newfileSize);
	BOOL SetData(unsigned char* BaseBuf, int basefileSize, unsigned char* NewBuf, int newfileSize);
	unsigned short GetDiffPackage(unsigned char *pBuf);


private:

	unsigned char *pBaseBinBuf;
	unsigned char *pNewBinBuf;

	int basebin_len;
	int newbin_len;

	void my_memfind();

	CArray<MatachedDataType, MatachedDataType&> MatchedItemArrPull;
	CArray<MatachedDataType, MatachedDataType&> MatchedItemArrPush;
	CArray<MatachedDataType, MatachedDataType&> MatchedItemArrStay;

	CArray<MatachedDataType, MatachedDataType&> AddressAlignedMatchedItemArr;
	CArray<DataFragListType, DataFragListType&> FragDataArr;
	CArray<MatachedDataType, MatachedDataType&> DiffPackageItemArr;

	int CalCulateScoreItem(MatachedDataType *pMatchedData);
	void CalculateScoreAndSelectMaxScore(MatachedDataType* pMatchedData);
	void ReleaseSubItemList(MatachedDataType* pMatchedItem);
	void CalculateOverLappedArea(CArray<MatachedDataType, MatachedDataType&>*pWriteList, CArray<MatachedDataType, MatachedDataType&>*pOverlappedList);
	void SaveUpdatePackageItems();
	void SaveDiffPackageItems();
	unsigned short DiffDataLen;
	unsigned short PackageDataLen;

	unsigned char* pDiffOutPut;
	DataFragType *pDataFrag;
	DataDiffType *pDataDiff;

};

