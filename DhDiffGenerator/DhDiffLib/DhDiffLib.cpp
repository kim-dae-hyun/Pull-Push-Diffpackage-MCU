/*
This fils impelmented Dhdiff generage algorithm
Creator: innobase@lginnotek.com
V1.0 : 2017.11.21 first create

*/

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif


#include "DhDiffLib.h"
#include "..\bzlib\bzlib.h"

#define MAX_MISMATCH_CNT	(DATA_TYPE)(sizeof(DATA_TYPE)+1)
#define MINIMUN_MATCH_CNT	(DATA_TYPE)(sizeof(DATA_TYPE)+sizeof(DATA_TYPE)+1)    // Minimum match length needed to make fragment data worthwhile.
#define FRAG_DATA_HEAD_LEN	  (DATA_TYPE)(sizeof(DATA_TYPE)+sizeof(DATA_TYPE))//( (unsigned int) &( ((DataFragSaveType *) 0)->DataArr ) ) 
#define MINIMUM_DISTANCE_FRAG_DATA	(DATA_TYPE)(DATA_TYPE)(sizeof(DATA_TYPE)+sizeof(DATA_TYPE)+1)
#define BASE_IMG_WINDOW_SIZE	(DATA_TYPE)(MINIMUM_DISTANCE_FRAG_DATA + MAX_MISMATCH_CNT)

template<class T> void DhDiffLib::QSortCArray(T& t, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	if (t.GetSize() <= 0)
	{
		return;
	}

	qsort(t.GetData(), t.GetSize(), sizeof(t[0]), compare);
}

int CompareSoruceAddressIncrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return (p1->SourceOffset - p2->SourceOffset);
}

int CompareSoruceEndAddressIncrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return ((p1->SourceOffset + p1->MatchedLength) - (p2->SourceOffset + p2->MatchedLength));
}

int CompareMatchedLengthDecrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return (p2->MatchedLength - p1->MatchedLength);
}

int CompareTargetAddressIncrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return (p1->TargetOffset - p2->TargetOffset);
}

int CompareTargetEndAddressIncrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return ((p1->TargetOffset + p1->MatchedLength) - (p2->TargetOffset + p2->MatchedLength));
}

int CompareTargetAddressDecrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return (p2->TargetOffset - p1->TargetOffset);
}

int OverlappedCompare(const void *arg1, const void *arg2)
{
	const MatachedDataType *data1 = (const MatachedDataType*)arg1;
	const MatachedDataType *data2 = (const MatachedDataType*)arg2;
	/// TODO: Add a proper overlap comparison if this helper is used with bsearch.
	return 0;
}

DhDiffLib::DhDiffLib()
{
	pDiffOutPut = NULL;
	pBaseBinBuf = NULL;
	pNewBinBuf = NULL;
	bBebugInfoFileOut = FALSE;
}

DhDiffLib::~DhDiffLib()
{
	if (pDiffOutPut)
	{
		delete pDiffOutPut;
		pDiffOutPut = NULL;
	}
	if (bFileBufMemoryAlloc)
	{
		if (pBaseBinBuf)
			free(pBaseBinBuf);
		
		if (pNewBinBuf)
			free(pNewBinBuf);

		bFileBufMemoryAlloc = FALSE;
	}
}

void DhDiffLib::err(char a, char* format, char* param)
{
	printf(format, param);
	exit(1);
}

void DhDiffLib::err(char a, char* format)
{
	printf(format);
	exit(1);
}

boolean DhDiffLib::SetData(char* basefilename, char* newfilename)
{
	FILE *fp;
	unsigned int filelen;

	fp = fopen(basefilename, "rb");
	if (fp)
	{
		printf("Open base file was failed");
		return FALSE;
	}
	fseek(fp, 0, SEEK_END);
	if (fp)
	{
		printf("Open base file was failed");
		return FALSE;
	}
	filelen = ftell(fp);
	if (filelen > MAX_FILE_SIZE)
	{
		printf("File Size is over 64KB");
		return FALSE;
	}
	basebin_len = filelen;
	if (pBaseBinBuf)
		free(pBaseBinBuf);
	pBaseBinBuf = (unsigned char*)malloc(MAX_FILE_SIZE);
	fseek(fp, 0, SEEK_SET);
	fread(pBaseBinBuf, 1, basebin_len, fp);
	fclose(fp);

	fp = fopen(newfilename, "rb");
	if (fp)
	{
		printf("Open new file was failed");
		return FALSE;
	}
	fseek(fp, 0, SEEK_END);
	if (fp)
	{
		printf("Open new file was failed");
		return FALSE;
	}
	filelen = ftell(fp);
	if (filelen > MAX_FILE_SIZE)
	{
		printf("File Size is over 64KB");
		return FALSE;
	}
	newbin_len = filelen;
	if (pNewBinBuf)
		free(pNewBinBuf);
	pNewBinBuf = (unsigned char*)malloc(MAX_FILE_SIZE);
	fseek(fp, 0, SEEK_SET);
	fread(pNewBinBuf, 1, newbin_len, fp);
	fclose(fp);

	bFileBufMemoryAlloc = TRUE;

	pShiftData = NULL;
	pFragData = NULL;
	ShiftDataLen = 0;
	FragDataLen = 0;
	return TRUE;
}

boolean DhDiffLib::SetData(unsigned char* BaseBuf, unsigned int basefileSize, unsigned char* NewBuf, unsigned int newfileSize)
{
	if (bFileBufMemoryAlloc)
	{
		if (pBaseBinBuf)
		{
			free(pBaseBinBuf);
			pBaseBinBuf = NULL;
		}

		if (pNewBinBuf)
		{
			free(pNewBinBuf);
			pNewBinBuf = NULL;
		}
		bFileBufMemoryAlloc = FALSE;
	}
	if (basefileSize > MAX_FILE_SIZE)
		return FALSE;
	if (newfileSize > MAX_FILE_SIZE)
		return FALSE;
	if (BaseBuf == NULL)
		return FALSE;
	if (NewBuf == NULL)
		return FALSE;
	pBaseBinBuf = BaseBuf;
	basebin_len = basefileSize;
	pNewBinBuf = NewBuf;
	newbin_len = newfileSize;

	pShiftData = NULL;
	pFragData = NULL;
	ShiftDataLen = 0;
	FragDataLen = 0;

	return TRUE;
}

void DhDiffLib::SetDebugInfoFileOut(boolean set)
{
	bBebugInfoFileOut = set;
}

void DhDiffLib::SetDebugInfoFilePath(char* pathStr)
{
	strcpy(DebugFilePath, pathStr);
	DebugFilePathLen = strlen(pathStr);
}

void DhDiffLib::SetSuffixArrayAlgorithm(boolean set)
{
	bUseSuffixArrayAlgorithm = set;
}

void DhDiffLib::GenerateDiffPackage(void(__cdecl *progressfunc)(int percent), int Bias)
{

	MatachedDataType* pMatchedDataCur;
	MatachedDataType* pMatchedDataTemp;


	char Buf[64];
	if(bUseSuffixArrayAlgorithm)
		bsdiff_find(progressfunc);
	else
		my_memfind(progressfunc);

	if (bBebugInfoFileOut)
	{
		sprintf(Buf, "0_Pattern_Find(0x%04X)", Bias);
		SaveDebugInfo(Buf);
	}

	merge_sort_linked_list(&pMatchedItemArrPullList, CompareTargetAddressIncrease);
	merge_sort_linked_list(&pMatchedItemArrPushList, CompareTargetAddressDecrease);

//	pMatchedItemArrPullList = insertion_sort_linked_list(pMatchedItemArrPullList, CompareTargetAddressIncrease);
//	pMatchedItemArrPushList = insertion_sort_linked_list(pMatchedItemArrPushList, CompareTargetAddressDecrease);



	if (bBebugInfoFileOut)
	{
		sprintf(Buf, "1_TargetAdd_Sorted(0x%04X)", Bias);
		SaveDebugInfo(Buf);
	}

	if (mPreferredOprt == PULL_OPERATION_PREFERRED)
	{
		pMatchedItemArrPullList = DeleteOverlappedList(pMatchedItemArrPullList, pMatchedItemArrPushList);
		if (progressfunc)
			progressfunc(85);

		pMatchedItemArrPushList = CalculateOverLappedArea(pMatchedItemArrPullList, pMatchedItemArrPushList);
		if (bBebugInfoFileOut)
		{
			sprintf(Buf, "2_OverLappedChecked(0x%04X)", Bias);
			SaveDebugInfo(Buf);
		}
	}
	else
	{
		pMatchedItemArrPushList = DeleteOverlappedList(pMatchedItemArrPushList, pMatchedItemArrPullList);
		if (progressfunc)
			progressfunc(85);

		pMatchedItemArrPullList = CalculateOverLappedArea(pMatchedItemArrPushList, pMatchedItemArrPullList);
		if (bBebugInfoFileOut)
		{
			sprintf(Buf, "2_OverLappedChecked(0x%04X)", Bias);
			SaveDebugInfo(Buf);
		}
	}

	if (progressfunc)
		progressfunc(95);

	SaveDiffPackageItems(Bias);

	pMatchedItemArrStayList = MatchedItemArrCombine(pMatchedItemArrStayList, pMatchedItemArrPullList);
	pMatchedItemArrStayList = MatchedItemArrCombine(pMatchedItemArrStayList, pMatchedItemArrPushList);

	if (bBebugInfoFileOut)
	{
		sprintf(Buf, "3_CombineToStayList(0x%04X)", Bias);
		SaveDebugInfo(Buf,FALSE);
	}

	merge_sort_linked_list(&pMatchedItemArrStayList, CompareTargetAddressIncrease);
//	pMatchedItemArrStayList = insertion_sort_linked_list(pMatchedItemArrStayList, CompareTargetAddressIncrease);

	SaveUpdatePackageItems(Bias);

	if (bBebugInfoFileOut)
	{
		sprintf(Buf, "4_TargetAdd_Sorted(0x%04X)", Bias);
		SaveDebugInfo(Buf, FALSE);
	}

	pMatchedDataCur = pMatchedItemArrStayList;
	while (pMatchedDataCur)
	{
		pMatchedDataTemp = pMatchedDataCur;
		pMatchedDataCur = pMatchedDataCur->pNext;
		ReleaseSubItemList(pMatchedDataTemp);
		delete pMatchedDataTemp;
	}

	if (progressfunc)
		progressfunc(100);
}

void DhDiffLib::SetBZipCompress(boolean set)
{
	bUseBzCompress = set;
}

unsigned char* DhDiffLib::GetShiftDataPtr()
{
	return pShiftData;
}

unsigned char* DhDiffLib::GetFragDataPtr()
{
	return pFragData;
}

int DhDiffLib::GetShiftDataLen()
{
	return ShiftDataLen;
}

int DhDiffLib::GetFragDataLen()
{
	return FragDataLen;
}

void DhDiffLib::SetPreffredOperation(PrefferedOperationEnum PrefOprt)
{
	mPreferredOprt = PrefOprt;
}


MatachedDataType* DhDiffLib::MatchedItemArrCombine(MatachedDataType* pBase, MatachedDataType* pAdd)
{
	MatachedDataType* pMatchedDataCur;
	pMatchedDataCur = pBase;
	if (pMatchedDataCur == NULL)
		return pAdd;
	while (pMatchedDataCur)
	{
		if (pMatchedDataCur->pNext == NULL)
		{
			pMatchedDataCur->pNext = pAdd;
			break;
		}

		pMatchedDataCur = pMatchedDataCur->pNext;
	}
	return pBase;
}

unsigned char *DhDiffLib::GetDiffPackageBuf()
{
	if (pDiffOutPut)
		return pDiffOutPut;
	else
		return 0;
}

DATA_TYPE DhDiffLib::GetDiffPackageBufLen()
{
	if (pDiffOutPut)
		return PackageDataLen;
	else
		return 0;
}

boolean DhDiffLib::SaveDiffPackage(char* PathStr)
{
	FILE *cf;
	cf = fopen(PathStr, "wb");
	if (!cf)
	{
		return FALSE;
	}
	if (bUseBzCompress)
	{
		BZFILE * bz = NULL;
		int bzerror;
		const int blockSize100k = 5;

		bz = BZ2_bzWriteOpen(&bzerror, cf,
			blockSize100k, 0, 30);
		if (bzerror != BZ_OK) err(1, "Problem bzWriteOpen");
		if ((PackageDataLen != BZ2_bzwrite(bz, pDiffOutPut, PackageDataLen)) || (bzerror != BZ_OK)) err(1, "bzwrite");
		BZ2_bzWriteClose(&bzerror, bz, 0, NULL, NULL);
	}
	else
		fwrite((void*)pDiffOutPut, PackageDataLen, 1, cf);

	fclose(cf);

	return TRUE;
}

boolean DhDiffLib::SaveFile(char* PathStr, unsigned char *pBuf, int len)
{
	FILE *cf;
	cf = fopen(PathStr, "wb");
	if (!cf)
	{
		return FALSE;
	}


	if (bUseBzCompress)
	{
		BZFILE * bz = NULL;
		int bzerror;
		const int blockSize100k = 5;

		bz = BZ2_bzWriteOpen(&bzerror, cf,
			blockSize100k, 0, 30);
		if (bzerror != BZ_OK) err(1, "Problem bzWriteOpen");
		if ((PackageDataLen != BZ2_bzwrite(bz, pBuf, len)) || (bzerror != BZ_OK)) err(1, "bzwrite");
		BZ2_bzWriteClose(&bzerror, bz, 0, NULL, NULL);
	}
	else
		fwrite((void*)pBuf, len, 1, cf);

	fclose(cf);

	return TRUE;
}

void DhDiffLib::my_memfind(void(__cdecl *progressfunc)(int percent))
{
	DATA_TYPE i; // Base-image scan offset.
	DATA_TYPE j;
	DATA_TYPE k;
	DATA_TYPE mismatchcnt;
	DATA_TYPE MatchedCnt;
	DATA_TYPE fragDataCnt;
	DATA_TYPE fragDataTotalLength;
	DATA_TYPE fragdatalen;
	DATA_TYPE MatchedDataLenBetweenFragDatas;
	DATA_TYPE MatchedDataLenBetweenFragDatasAvailable;  // Matched bytes available between fragment ranges.



	MatachedDataType MatchedData;
	MatachedDataType PrevMatchedData;
	MatachedDataType *pLastMatchedData = NULL;
	MatachedDataType *pSubItemList = NULL;


	MatachedDataType *pMatchedItemArrPullListCur = NULL;
	MatachedDataType *pMatchedItemArrPushListCur = NULL;
	MatachedDataType *pMatchedItemArrStayListCur = NULL;



	DataFragLinkType *DataFragOneByteListHead = NULL;
	DataFragLinkType *DataFragOneByteListCur = NULL;
	DataFragLinkType *DataFragOneByteListPrev = NULL;
	DataFragLinkType *DataFragOneByteListTemp = NULL;



	pMatchedItemArrPullList = NULL;
	pMatchedItemArrPushList = NULL;
	pMatchedItemArrStayList = NULL;



	ZeroMemory(&PrevMatchedData, sizeof(MatachedDataType));

	DataFragOneByteListHead = DataFragOneByteListCur = NULL;

	for (k = 0; k < newbin_len - MINIMUN_MATCH_CNT;) // Skip positions with fewer than the minimum match bytes remaining.
	{
		if (progressfunc)
			progressfunc(k / (newbin_len + newbin_len/10) * 100);

		MatchedCnt = 0;

		ZeroMemory(&MatchedData, sizeof(MatachedDataType));
		for (i = 0; i < basebin_len - MINIMUN_MATCH_CNT;) // Skip positions with fewer than the minimum match bytes remaining.
		{
			mismatchcnt = 0;
			fragDataCnt = 0;
			fragDataTotalLength = 0;

			if (*(pBaseBinBuf + i) == *(pNewBinBuf + k)) // Start matching when the first bytes are equal.
			{
				// Compare the candidate sequences starting at offsets i and k.
				j = 0;
				while (1)
				{
					j++;
					if (*(pBaseBinBuf + i + j) != *(pNewBinBuf + k + j))
					{
						if (j < MINIMUN_MATCH_CNT) // Discard candidates shorter than the minimum match length.
						{
							break;
						}
						mismatchcnt++;
						if (mismatchcnt >= MAX_MISMATCH_CNT) // End the candidate after too many mismatches.
						{
							if (DataFragOneByteListCur) // Adjust any fragment range accumulated for this candidate.
							{
								if (DataFragOneByteListCur->len < MAX_MISMATCH_CNT) // Discard a fragment range shorter than the mismatch window.
								{
									fragDataTotalLength -= DataFragOneByteListCur->len; // Remove its bytes from the total fragment length.

									fragDataCnt--; // Decrement the fragment-range count.
									delete DataFragOneByteListCur->pData; // Release the fragment data buffer.
									delete DataFragOneByteListCur; // Release the fragment range.
									DataFragOneByteListCur = NULL;
									if (DataFragOneByteListPrev)
										DataFragOneByteListPrev->pNext = NULL;
									else // The current range is the head; clear the list.
										DataFragOneByteListHead = NULL;
								}
								else // Trim trailing bytes covered by the mismatch window.
								{
									DataFragOneByteListCur->len -= (MatchedDataLenBetweenFragDatasAvailable + MAX_MISMATCH_CNT - 1); // Exclude bytes now covered by the match.
									fragDataTotalLength -= (MatchedDataLenBetweenFragDatasAvailable + MAX_MISMATCH_CNT - 1); // Update the total fragment length.
								}
							}
							break;
						}
						// Start a fragment range for the differing bytes.
						if (DataFragOneByteListHead == NULL)
						{
							DataFragOneByteListHead = new DataFragLinkType;
							DataFragOneByteListCur = DataFragOneByteListHead;
							DataFragOneByteListPrev = NULL;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = k + j;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + k + j);
							fragDataCnt++;
							MatchedDataLenBetweenFragDatasAvailable = 0;
							fragDataTotalLength++;
						}
						else if (DataFragOneByteListCur->Address + DataFragOneByteListCur->len + MINIMUM_DISTANCE_FRAG_DATA <= k + j) // Start a new range when the gap justifies a separate fragment.
						{
							DataFragOneByteListPrev = DataFragOneByteListCur;
							DataFragOneByteListCur->pNext = new DataFragLinkType;
							DataFragOneByteListCur = DataFragOneByteListCur->pNext;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = k + j;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + k + j);
							fragDataCnt++;
							MatchedDataLenBetweenFragDatasAvailable = 0;
							fragDataTotalLength++;
						}
						else // Extend the current range across a short gap between differing bytes.
						{
							MatchedDataLenBetweenFragDatas = k + j - (DataFragOneByteListCur->Address + DataFragOneByteListCur->len); // Count matching bytes between the current range and this mismatch.
							if (MatchedDataLenBetweenFragDatas > 0) // Preserve the matching bytes included in the extended range.
								MatchedDataLenBetweenFragDatasAvailable = MatchedDataLenBetweenFragDatas; 
							fragdatalen = MatchedDataLenBetweenFragDatas + 1; // Include the gap and the differing byte in the fragment.
							DataFragOneByteListCur->pData = (unsigned char*)realloc(DataFragOneByteListCur->pData, DataFragOneByteListCur->len + fragdatalen);
							memcpy(DataFragOneByteListCur->pData + DataFragOneByteListCur->len, (unsigned char*)(pNewBinBuf + k + j - MatchedDataLenBetweenFragDatas), fragdatalen);
							DataFragOneByteListCur->len += fragdatalen;
							fragDataTotalLength += fragdatalen;
						}
					}
					else
					{
						//mismatchcnt--;
						//if (mismatchcnt < 0)
						//if (mismatchcnt > 0)
						//	mismatchcnt--;
						//else
						mismatchcnt = 0;
					}

					if (i + j + 1 >= basebin_len)
					{
						j += MAX_MISMATCH_CNT;
						break;
					}
					if (k + j + 1>= newbin_len)
					{
						j += MAX_MISMATCH_CNT;
						break;
					}
				}// while (1)

				if (j >= BASE_IMG_WINDOW_SIZE)
				{
					MatchedCnt++;

					if (MatchedCnt == 1)
					{
						pSubItemList = &MatchedData;
					}
					else
					{
						pSubItemList->pSub = new MatachedDataType;
						pSubItemList = pSubItemList->pSub;
					}
					pSubItemList->pSub = NULL;

					pSubItemList->MatchedLength = j - MAX_MISMATCH_CNT + 1; // Exclude the trailing mismatch window from the match length.
					pSubItemList->SourceOffset = i;
					pSubItemList->TargetOffset = k;
					pSubItemList->OriginalLen = j - MAX_MISMATCH_CNT + 1;
					pSubItemList->pDataFragHead = DataFragOneByteListHead;
					pSubItemList->FragDataCnt = fragDataCnt;
					pSubItemList->FragDataLength = fragDataTotalLength;

					MatchedData.SubItemCnt = MatchedCnt - 1;
					DataFragOneByteListHead = NULL;
					DataFragOneByteListCur = NULL;
					i += (j - MAX_MISMATCH_CNT + 1);
				}// if (j >= BASE_IMG_WINDOW_SIZE)
				else
				{
					while (DataFragOneByteListHead)
					{
						DataFragOneByteListTemp = DataFragOneByteListHead;
						DataFragOneByteListHead = DataFragOneByteListHead->pNext;
						delete DataFragOneByteListTemp->pData;
						delete DataFragOneByteListTemp;
					}
					DataFragOneByteListHead = NULL;
					DataFragOneByteListCur = NULL;
					i++;
				}
			}// if the first bytes of the candidate sequences match
			else
				i++;
		}
		CalculateScoreAndSelectMaxScore(&MatchedData);

		if (MatchedData.Score > 0) // Keep matches that reduce the encoded package size.
		{
			if (MatchedData.TargetOffset < MatchedData.SourceOffset)
			{
				if (pMatchedItemArrPullList == NULL)
				{
					pMatchedItemArrPullList = new MatachedDataType;
					pMatchedItemArrPullListCur = pMatchedItemArrPullList;
				}
				else
				{
					pMatchedItemArrPullListCur->pNext = new MatachedDataType;
					pMatchedItemArrPullListCur = pMatchedItemArrPullListCur->pNext;
				}
				*pMatchedItemArrPullListCur = MatchedData;
				pMatchedItemArrPullListCur->pNext = NULL;

			}
			else if (MatchedData.TargetOffset > MatchedData.SourceOffset)
			{
				if (pMatchedItemArrPushList == NULL)
				{
					pMatchedItemArrPushList = new MatachedDataType;
					pMatchedItemArrPushListCur = pMatchedItemArrPushList;
				}
				else
				{
					pMatchedItemArrPushListCur->pNext = new MatachedDataType;
					pMatchedItemArrPushListCur = pMatchedItemArrPushListCur->pNext;
				}
				*pMatchedItemArrPushListCur = MatchedData;
				pMatchedItemArrPushListCur->pNext = NULL;

			}
			else
			{
				if (pMatchedItemArrStayList == NULL)
				{
					pMatchedItemArrStayList = new MatachedDataType;
					pMatchedItemArrStayListCur = pMatchedItemArrStayList;
				}
				else
				{
					pMatchedItemArrStayListCur->pNext = new MatachedDataType;
					pMatchedItemArrStayListCur = pMatchedItemArrStayListCur->pNext;
				}
				*pMatchedItemArrStayListCur = MatchedData;
				pMatchedItemArrStayListCur->pNext = NULL;

			}
			if (MatchedData.MatchedLength > 0)
				k += MatchedData.MatchedLength;
		}
		else
		{
			ReleaseSubItemList(&MatchedData);
			k++;
		}

	}//loop _new bin

}

void DhDiffLib::SaveDebugInfo(char* sPostFix, char bSaveAll)
{
	int j;
	char filename[256];
	char buf[256];

	DataFragLinkType *DataFragOneByteListTemp = NULL;
	MatachedDataType *pMatchedItemArrPullListCur = NULL;
	MatachedDataType *pMatchedItemArrPushListCur = NULL;
	MatachedDataType *pMatchedItemArrStayListCur = NULL;

	FILE *cf;
	if (bSaveAll)
	{
		sprintf(buf, "debugmatch_pull%s.txt", sPostFix);
		strcpy(filename, DebugFilePath);
		strcpy(filename+ DebugFilePathLen, buf);

		cf = fopen(filename, "w");
		if (!cf)
			err(1, "Debug File Open Error");

		pMatchedItemArrPullListCur = pMatchedItemArrPullList;

		while (pMatchedItemArrPullListCur)
		{
			sprintf(buf, "T:%04X S:%04X L:%04X(%04d) OrigL:%04X(%04d) FargCnd:%d FragLen:%d Score:%d\n", pMatchedItemArrPullListCur->TargetOffset, pMatchedItemArrPullListCur->SourceOffset, pMatchedItemArrPullListCur->MatchedLength, pMatchedItemArrPullListCur->MatchedLength, pMatchedItemArrPullListCur->OriginalLen, pMatchedItemArrPullListCur->OriginalLen, pMatchedItemArrPullListCur->FragDataCnt, pMatchedItemArrPullListCur->FragDataLength, pMatchedItemArrPullListCur->Score);
			fwrite(buf, strlen(buf), 1, cf);
			DataFragOneByteListTemp = pMatchedItemArrPullListCur->pDataFragHead;
			while (DataFragOneByteListTemp)
			{
				sprintf(buf, " -A:%04X L:%04X(%04d) D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len, DataFragOneByteListTemp->len);
				fwrite(buf, strlen(buf), 1, cf);

				for (j = 0; j < DataFragOneByteListTemp->len; j++)
				{
					sprintf(buf, "%02X ", DataFragOneByteListTemp->pData[j]);
					fwrite(buf, strlen(buf), 1, cf);
				}
				fwrite("\n", 1, 1, cf);
				DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
			}
			pMatchedItemArrPullListCur = pMatchedItemArrPullListCur->pNext;
		}
		fclose(cf);


		sprintf(buf, "debugmatch_push%s.txt", sPostFix);
		strcpy(filename, DebugFilePath);
		strcpy(filename + DebugFilePathLen, buf);
		cf = fopen(filename, "w");
		if (!cf)
			err(1, "Debug File Open Error");

		pMatchedItemArrPushListCur = pMatchedItemArrPushList;
		while (pMatchedItemArrPushListCur)
		{
			sprintf(buf, "T:%04X S:%04X L:%04X(%04d) OrigL:%04X(%04d) FargCnd:%d FragLen:%d Score:%d\n", pMatchedItemArrPushListCur->TargetOffset, pMatchedItemArrPushListCur->SourceOffset, pMatchedItemArrPushListCur->MatchedLength, pMatchedItemArrPushListCur->MatchedLength, pMatchedItemArrPushListCur->OriginalLen, pMatchedItemArrPushListCur->OriginalLen, pMatchedItemArrPushListCur->FragDataCnt, pMatchedItemArrPushListCur->FragDataLength, pMatchedItemArrPushListCur->Score);
			fwrite(buf, strlen(buf), 1, cf);

			DataFragOneByteListTemp = pMatchedItemArrPushListCur->pDataFragHead;
			while (DataFragOneByteListTemp)
			{
				sprintf(buf, " -A:%04X L:%04X(%04d) D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len, DataFragOneByteListTemp->len);
				fwrite(buf, strlen(buf), 1, cf);

				for (j = 0; j < DataFragOneByteListTemp->len; j++)
				{
					sprintf(buf, "%02X ", DataFragOneByteListTemp->pData[j]);
					fwrite(buf, strlen(buf), 1, cf);
				}
				fwrite("\n", 1, 1, cf);

				DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
			}
			pMatchedItemArrPushListCur = pMatchedItemArrPushListCur->pNext;
		}
		fclose(cf);
	}

	sprintf(buf, "debugmatch_stay%s.txt", sPostFix);
	strcpy(filename, DebugFilePath);
	strcpy(filename + DebugFilePathLen, buf);

	cf = fopen(filename, "w");
	if (!cf)
		err(1, "Debug File Open Error");
	pMatchedItemArrStayListCur = pMatchedItemArrStayList;
	while(pMatchedItemArrStayListCur)
	{
		sprintf(buf, "T:%04X S:%04X L:%04X(%04d) OrigL:%04X(%04d) FargCnd:%d FragLen:%d Score:%d\n", pMatchedItemArrStayListCur->TargetOffset, pMatchedItemArrStayListCur->SourceOffset, pMatchedItemArrStayListCur->MatchedLength, pMatchedItemArrStayListCur->MatchedLength, pMatchedItemArrStayListCur->OriginalLen, pMatchedItemArrStayListCur->OriginalLen, pMatchedItemArrStayListCur->FragDataCnt, pMatchedItemArrStayListCur->FragDataLength, pMatchedItemArrStayListCur->Score);
		fwrite(buf, strlen(buf), 1, cf);

		DataFragOneByteListTemp = pMatchedItemArrStayListCur->pDataFragHead;
		while (DataFragOneByteListTemp)
		{
			sprintf(buf, " -A:%04X L:%04X(%04d) D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len, DataFragOneByteListTemp->len);
			fwrite(buf, strlen(buf), 1, cf);

			for (j = 0; j < DataFragOneByteListTemp->len; j++)
			{
				sprintf(buf, "%02X ", DataFragOneByteListTemp->pData[j]);
				fwrite(buf, strlen(buf), 1, cf);
			}
			fwrite("\n", 1, 1, cf);
			DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
		}
		pMatchedItemArrStayListCur = pMatchedItemArrStayListCur->pNext;
	}


	sprintf(buf, "\n===========================================\n");
	fwrite(buf, strlen(buf), 1, cf);
	sprintf(buf, "PackageShiftDataLen=%04d Total Score=%04d ShifDataCoveredLen=%d\n",ShiftDataLen, TotalScore, ShifDataCoveredLen);
	fwrite(buf, strlen(buf), 1, cf);
	sprintf(buf, "ShiftDataCnt=%04d PullShifDataCnt=%04d PushShifDataCnt=%04d\n", PullShifDataCnt + PushShifDataCnt, PullShifDataCnt, PushShifDataCnt);
	fwrite(buf, strlen(buf), 1, cf);
	sprintf(buf, "FragDataLen=%04d FragDataCnt=%04d\n", FragDataLen, FragDataTotCnt);
	fwrite(buf, strlen(buf), 1, cf);
	fclose(cf);
}

int DhDiffLib::CalCulateScoreItem(MatachedDataType *pMatchedData)
{

	int AllFragDataLen = 0;
	int CombineDataLen = 0;
	int Partialfragdatalen = 0;

	Partialfragdatalen = pMatchedData->FragDataCnt * (FRAG_DATA_HEAD_LEN) + (pMatchedData->FragDataLength);
	
	AllFragDataLen = FRAG_DATA_HEAD_LEN + pMatchedData->MatchedLength;
	CombineDataLen = sizeof(DataShiftSaveType) + Partialfragdatalen;

	return AllFragDataLen - CombineDataLen; // Bytes saved by encoding this match as a shift.
}

MatachedDataType* DhDiffLib::DeleteOverlappedList(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList)
{
	MatachedDataType *wMatchedData;
	MatachedDataType *wMatchedDataPrev;

	MatachedDataType *oMatchedData;
	MatachedDataType *oMatchedDataPrev;

	wMatchedData = pWriteList;
	wMatchedDataPrev = NULL;

	while (wMatchedData) // Traverse the write candidates.
	{
		oMatchedData = pOverlappedList;
		oMatchedDataPrev = NULL;
		while (oMatchedData)
		{
			if (wMatchedData->TargetOffset >= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength <= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // The write target range is fully contained in the other source range.
			{
				ReleaseSubItemList(wMatchedData);

				if (wMatchedDataPrev)
				{
					wMatchedDataPrev->pNext = wMatchedData->pNext;
					delete wMatchedData;
					wMatchedData = wMatchedDataPrev;
				}
				else
				{
					pWriteList = wMatchedData->pNext;
					delete wMatchedData;
					wMatchedData = NULL;
				}
				break;
			}
			oMatchedData = oMatchedData->pNext;
		}
		if (wMatchedData == NULL)
		{
			wMatchedDataPrev = NULL;
			wMatchedData = pWriteList;
		}
		else
		{
			wMatchedDataPrev = wMatchedData;
			wMatchedData = wMatchedData->pNext;
		}
	}
	return pWriteList;
}

MatachedDataType* DhDiffLib::CalculateOverLappedArea(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList)
{
	MatachedDataType *wMatchedData;
	MatachedDataType *wMatchedDataPrev;

	MatachedDataType *oMatchedData;
	MatachedDataType *oMatchedDataPrev;

	DataFragLinkType *pDataFragPrev;
	DataFragLinkType *pDataFragCur;
	DataFragLinkType *pDataFragTmp;

	wMatchedData = pWriteList;
	wMatchedDataPrev = NULL;
	int i;

	while(wMatchedData)
	{
		oMatchedData = pOverlappedList;
		oMatchedDataPrev = NULL;
		while (oMatchedData)
		{
			if (wMatchedData->TargetOffset <= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength >= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // The other source range is fully contained in the write target range.
			{
				ReleaseSubItemList(oMatchedData);
				if (oMatchedDataPrev)
				{
					oMatchedDataPrev->pNext = oMatchedData->pNext;
					delete oMatchedData;
					oMatchedData = oMatchedDataPrev;
				}
				else
				{
					pOverlappedList = oMatchedData->pNext;
					delete oMatchedData;
					oMatchedData = NULL;
				}

			}
			else if (wMatchedData->TargetOffset > oMatchedData->SourceOffset && wMatchedData->TargetOffset <= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // The write target start overlaps the other source range.
			{
				oMatchedData->MatchedLength = wMatchedData->TargetOffset - oMatchedData->SourceOffset;
				pDataFragCur = oMatchedData->pDataFragHead;
				pDataFragPrev = NULL;
				while (pDataFragCur)
				{
					if (pDataFragCur->Address >= oMatchedData->TargetOffset + oMatchedData->MatchedLength) // The fragment starts outside the truncated range.
					{
						oMatchedData->FragDataCnt--;
						oMatchedData->FragDataLength -= pDataFragCur->len;
						pDataFragTmp = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
						if (pDataFragPrev)
							pDataFragPrev->pNext = pDataFragCur;
						else
						{
							oMatchedData->pDataFragHead = pDataFragCur;
							pDataFragPrev = NULL;
						}
						delete pDataFragTmp->pData;
						delete pDataFragTmp;
					}
					else if (pDataFragCur->Address < oMatchedData->TargetOffset + oMatchedData->MatchedLength && pDataFragCur->Address + pDataFragCur->len > oMatchedData->TargetOffset + oMatchedData->MatchedLength) // Truncate a fragment that extends past the new end.
					{
						oMatchedData->FragDataLength -= (pDataFragCur->Address + pDataFragCur->len - (oMatchedData->TargetOffset + oMatchedData->MatchedLength));
						pDataFragCur->len = oMatchedData->TargetOffset + oMatchedData->MatchedLength - pDataFragCur->Address;
						pDataFragPrev = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
					}
					else
					{
						pDataFragPrev = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
					}
				}

				oMatchedData->Score = CalCulateScoreItem(oMatchedData);
				if (oMatchedData->Score <= 0)
				{
					ReleaseSubItemList(oMatchedData);
					if (oMatchedDataPrev)
					{
						oMatchedDataPrev->pNext = oMatchedData->pNext;
						delete oMatchedData;
						oMatchedData = oMatchedDataPrev;
					}
					else
					{
						pOverlappedList = oMatchedData->pNext;
						delete oMatchedData;
						oMatchedData = NULL;
					}
				}
			}
			else if (wMatchedData->TargetOffset + wMatchedData->MatchedLength >= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength < oMatchedData->SourceOffset + oMatchedData->MatchedLength) // The write target end overlaps the other source range.
			{
				oMatchedData->MatchedLength = oMatchedData->SourceOffset + oMatchedData->MatchedLength - (wMatchedData->TargetOffset + wMatchedData->MatchedLength);
				oMatchedData->TargetOffset += (wMatchedData->TargetOffset + wMatchedData->MatchedLength - oMatchedData->SourceOffset);
				oMatchedData->SourceOffset = wMatchedData->TargetOffset + wMatchedData->MatchedLength;

				pDataFragCur = oMatchedData->pDataFragHead;
				pDataFragPrev = NULL;
				while (pDataFragCur)
				{
					if (pDataFragCur->Address + pDataFragCur->len <= oMatchedData->TargetOffset) // The fragment ends before the new start.
					{
						oMatchedData->FragDataCnt--;
						oMatchedData->FragDataLength -= pDataFragCur->len;
						pDataFragTmp = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
						if (pDataFragPrev)
							pDataFragPrev->pNext = pDataFragCur;
						else
						{
							oMatchedData->pDataFragHead = pDataFragCur;
							pDataFragPrev = NULL;
						}
						delete pDataFragTmp->pData;
						delete pDataFragTmp;
					}
					else if (pDataFragCur->Address < oMatchedData->TargetOffset && pDataFragCur->Address + pDataFragCur->len > oMatchedData->TargetOffset) // Trim a fragment that overlaps the new start.
					{
						oMatchedData->FragDataLength -= (oMatchedData->TargetOffset - pDataFragCur->Address);
						pDataFragCur->len = pDataFragCur->Address + pDataFragCur->len - oMatchedData->TargetOffset;
						for (i = 0; i < pDataFragCur->len; i++) // Move the remaining bytes to the start of the buffer.
							pDataFragCur->pData[i] = pDataFragCur->pData[i + oMatchedData->TargetOffset - pDataFragCur->Address];
						pDataFragCur->Address = oMatchedData->TargetOffset; // Update the fragment address.

						pDataFragPrev = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
					}
					else
					{
						pDataFragPrev = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
					}

				}
				oMatchedData->Score = CalCulateScoreItem(oMatchedData);
				if (oMatchedData->Score <= 0)
				{
					ReleaseSubItemList(oMatchedData);
					if (oMatchedDataPrev)
					{
						oMatchedDataPrev->pNext = oMatchedData->pNext;
						delete oMatchedData;
						oMatchedData = oMatchedDataPrev;
					}
					else
					{
						pOverlappedList = oMatchedData->pNext;
						delete oMatchedData;
						oMatchedData = NULL;
					}

				}
			}
			oMatchedDataPrev = oMatchedData;
			if(oMatchedData == NULL)
				oMatchedData = pOverlappedList;
			else
				oMatchedData = oMatchedData->pNext;
		}
		wMatchedData = wMatchedData->pNext;
	}
	return pOverlappedList;
}

void DhDiffLib::SaveDiffPackageItems(int Bias)
{
	MatachedDataType *pMatchedDataCur;

	ShiftDataLen = 0;
	PushShifDataCnt = 0;
	PullShifDataCnt = 0;
	ShifDataCoveredLen = 0;
	TotalScore = 0;
	if (pDiffOutPut == NULL)
		pDiffOutPut = new unsigned char[newbin_len + basebin_len + 5*sizeof(DATA_TYPE)];
	else
	{
		delete pDiffOutPut;
		pDiffOutPut = new unsigned char[newbin_len + basebin_len + 5 * sizeof(DATA_TYPE)];
	}

	pDataDiff = (DataShiftSaveType*)(pDiffOutPut + sizeof(DATA_TYPE));
	if (mPreferredOprt == PULL_OPERATION_PREFERRED)
		pMatchedDataCur = pMatchedItemArrPullList;	
	else
		pMatchedDataCur = pMatchedItemArrPushList;
	while(pMatchedDataCur)
	{
		TotalScore += pMatchedDataCur->Score;
		ShifDataCoveredLen += pMatchedDataCur->MatchedLength;
		pDataDiff->Address = pMatchedDataCur->TargetOffset + Bias;
		pDataDiff->Offset = pMatchedDataCur->SourceOffset + Bias;
		pDataDiff->Length = pMatchedDataCur->MatchedLength;
		pDataDiff = pDataDiff + 1; // Advance by one shift-record structure.
		ShiftDataLen += sizeof(DataShiftSaveType);
		pMatchedDataCur = pMatchedDataCur->pNext;
		PullShifDataCnt++;
	}

	if (mPreferredOprt == PULL_OPERATION_PREFERRED)
		pMatchedDataCur = pMatchedItemArrPushList;
	else
		pMatchedDataCur = pMatchedItemArrPullList;
	while (pMatchedDataCur)
	{
		TotalScore += pMatchedDataCur->Score;
		ShifDataCoveredLen += pMatchedDataCur->MatchedLength;
		pDataDiff->Address = pMatchedDataCur->TargetOffset + Bias;
		pDataDiff->Offset = pMatchedDataCur->SourceOffset + Bias;
		pDataDiff->Length = pMatchedDataCur->MatchedLength;
		pDataDiff = pDataDiff + 1; // Advance by one shift-record structure.
		ShiftDataLen += sizeof(DataShiftSaveType);
		pMatchedDataCur = pMatchedDataCur->pNext;
		PushShifDataCnt++;
	}
	*(DATA_TYPE*)pDiffOutPut = ShiftDataLen;
	pShiftData = pDiffOutPut + sizeof(DATA_TYPE);
}

void DhDiffLib::SaveUpdatePackageItems(int Bias)
{
	DATA_TYPE j;
	DATA_TYPE Len = 0;
	DATA_TYPE copy_len = 0;

	DATA_TYPE FragItemLength;

	int StartAdd = 0;
	FragDataTotCnt = 0;
	
	DataFragSaveType *pDataFragPrev = NULL;


	MatachedDataType* pMatchedDataCur;
//	MatachedDataType* pMatchedDataTemp;

	DataFragLinkType* pDataFragPacket;

	pDataFrag = (DataFragSaveType*)(pDiffOutPut + ShiftDataLen + FRAG_DATA_HEAD_LEN);
	pDataFragPrev = NULL;
	FragDataLen = 0;


	if (pOneFragDataBuf == NULL)
		pOneFragDataBuf = new unsigned char[newbin_len + basebin_len + 5 * sizeof(DATA_TYPE)];
	else
	{
		delete pOneFragDataBuf;
		pOneFragDataBuf = new unsigned char[newbin_len + basebin_len + 5 * sizeof(DATA_TYPE)];
	}
	pDataFragOneByte = (DataFragSaveOneByteType*)pOneFragDataBuf;


	pMatchedDataCur = pMatchedItemArrStayList;
	if (pMatchedDataCur == NULL) // No match records were found; create an empty sentinel.
	{
		pMatchedDataCur = new MatachedDataType;
		pMatchedDataCur->pNext = NULL;
		pMatchedDataCur->pSub = NULL;
		pMatchedDataCur->TargetOffset = 0x00;
		pMatchedDataCur->MatchedLength = 0x00;
		pMatchedDataCur->pDataFragHead = NULL;
		pMatchedDataCur->FragDataCnt = 0;
	}

	while (pMatchedDataCur)
	{
		if (pMatchedDataCur->TargetOffset - StartAdd > 0) // Unmatched target data precedes the next match.
		{
			if (pDataFragPrev && (StartAdd - (pDataFragPrev->Address - Bias + pDataFragPrev->Length) <= FRAG_DATA_HEAD_LEN)) // Merge fragments when the gap is no larger than a fragment header.
			{
				copy_len = pMatchedDataCur->TargetOffset + Bias - pDataFragPrev->Address - pDataFragPrev->Length;
				memcpy(pDataFragPrev->DataArr+ pDataFragPrev->Length, pNewBinBuf + pDataFragPrev->Address - Bias + pDataFragPrev->Length, copy_len);
				pDataFragPrev->Length += copy_len;

				FragDataLen += copy_len;
				pDataFrag = (DataFragSaveType*)(pDataFragPrev->DataArr + pDataFragPrev->Length);
			}
			else
			{
				FragItemLength = pMatchedDataCur->TargetOffset - StartAdd;
				//if (FragItemLength > 1)
				{
					FragDataTotCnt++;
					pDataFrag->Address = StartAdd + Bias;
					pDataFrag->Length = FragItemLength;
					memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd, pDataFrag->Length);
					FragDataLen += (pDataFrag->Length + FRAG_DATA_HEAD_LEN);
					pDataFragPrev = pDataFrag;
					pDataFrag = (DataFragSaveType*)(pDataFrag->DataArr + pDataFrag->Length);
				}
			}
		}
		StartAdd = pMatchedDataCur->TargetOffset + pMatchedDataCur->MatchedLength;

		pDataFragPacket = pMatchedDataCur->pDataFragHead;
		for (j = 0; j < pMatchedDataCur->FragDataCnt; j++)
		{
			FragDataTotCnt++;
			pDataFrag->Address = pDataFragPacket->Address + Bias;
			pDataFrag->Length = pDataFragPacket->len;
			memcpy(pDataFrag->DataArr, pDataFragPacket->pData, pDataFragPacket->len);

			FragDataLen += (pDataFrag->Length + FRAG_DATA_HEAD_LEN);

			pDataFragPacket = pDataFragPacket->pNext;

			pDataFragPrev = pDataFrag;
			pDataFrag = (DataFragSaveType*)(pDataFrag->DataArr + pDataFrag->Length);
		}

		if (pMatchedDataCur->pNext == NULL) // Append any remaining target data after the final match.
		{
			if (StartAdd < newbin_len)
			{
				if (pDataFragPrev && (StartAdd - (pDataFragPrev->Address - Bias + pDataFragPrev->Length) <= FRAG_DATA_HEAD_LEN)) // Merge the trailing data when the gap is no larger than a fragment header.
				{
					copy_len = newbin_len - StartAdd;
					memcpy(pDataFragPrev->DataArr + pDataFragPrev->Length, pNewBinBuf + +StartAdd, copy_len);
					pDataFragPrev->Length += copy_len;
					FragDataLen += copy_len;
				}
				else
				{
					FragDataTotCnt++;
					pDataFrag->Address = StartAdd + Bias;
					pDataFrag->Length = newbin_len - StartAdd;
					memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd, pDataFrag->Length);
					FragDataLen += (pDataFrag->Length + FRAG_DATA_HEAD_LEN);
				}
			}
		}

//		pMatchedDataTemp = pMatchedDataCur;
		pMatchedDataCur = pMatchedDataCur->pNext;
//		ReleaseSubItemList(pMatchedDataTemp);
//		delete pMatchedDataTemp;
	}

	*(DATA_TYPE*)(pDiffOutPut + ShiftDataLen + sizeof(DATA_TYPE)) = FragDataLen;
	PackageDataLen = ShiftDataLen + FragDataLen + sizeof(DATA_TYPE)+ sizeof(DATA_TYPE);
	pFragData = (pDiffOutPut + ShiftDataLen + sizeof(DATA_TYPE) + sizeof(DATA_TYPE));
}

void DhDiffLib::CalculateScoreAndSelectMaxScore(MatachedDataType* pMatchedData)
{
	MatachedDataType* pMatchedDataCompare;
	MatachedDataType* pPrevData;
	MatachedDataType* pMatchedDataTemp;
	MatachedDataType  Temp;
	MatachedDataType  Temp2;
	DataFragLinkType *pDataFragCur;
	DataFragLinkType *pDataFragTmp;

	if (pMatchedData->SubItemCnt >= 1)
	{
		pMatchedDataCompare = pMatchedData->pSub;
		pPrevData = pMatchedData;

		while (pMatchedDataCompare)
		{
			pMatchedData->Score = CalCulateScoreItem(pMatchedData);
			pMatchedDataCompare->Score = CalCulateScoreItem(pMatchedDataCompare);

			if (pMatchedData->Score < pMatchedDataCompare->Score) // Promote the higher-scoring subitem to the main item.
			{
				while (pMatchedData->pSub != pMatchedDataCompare) // Remove subitems preceding the selected candidate.
				{
					pMatchedDataTemp = pMatchedData->pSub;
					pMatchedData->pSub = pMatchedData->pSub->pSub;
					pDataFragCur = pMatchedDataTemp->pDataFragHead;
					while (pDataFragCur)
					{
						pDataFragTmp = pDataFragCur;
						pDataFragCur = pDataFragCur->pNext;
						delete pDataFragTmp->pData;
						delete pDataFragTmp;
					}
					delete pMatchedDataTemp;
					pMatchedData->SubItemCnt--;
				}
				// Keep the main branch and discard the compared item.
				Temp = *pMatchedData;
				*pMatchedData = *pMatchedDataCompare;
				pDataFragCur = Temp.pDataFragHead;
				while (pDataFragCur)
				{
					pDataFragTmp = pDataFragCur;
					pDataFragCur = pDataFragCur->pNext;
					delete pDataFragTmp->pData;
					delete pDataFragTmp;
				}
				delete pMatchedDataCompare;

				// Update the number of remaining subitems.
				pMatchedData->SubItemCnt = Temp.SubItemCnt - 1;
				pMatchedDataCompare = pMatchedData->pSub; // Compare the main item with its next subitem.
				pPrevData = pMatchedData;
			}
			else if (pMatchedData->Score > pMatchedDataCompare->Score) // The main item has the higher score.
			{
				pMatchedDataTemp = pMatchedDataCompare;
				pPrevData->pSub = pMatchedDataCompare->pSub;
				pMatchedDataCompare = pMatchedDataCompare->pSub; // Advance to the next subitem.

				pDataFragCur = pMatchedDataTemp->pDataFragHead;
				while (pDataFragCur)
				{
					pDataFragTmp = pDataFragCur;
					pDataFragCur = pDataFragCur->pNext;
					delete pDataFragTmp->pData;
					delete pDataFragTmp;
				}
				delete pMatchedDataTemp; // Delete the discarded subitem.
				pMatchedData->SubItemCnt--;
			}
			else // Scores are equal.
			{
				if (abs(pMatchedDataCompare->TargetOffset - pMatchedDataCompare->SourceOffset) < abs(pMatchedData->TargetOffset - pMatchedData->SourceOffset)) // Prefer the candidate with the smaller source-to-target distance.
				{
					Temp = *pMatchedData;
					Temp2 = *pMatchedDataCompare;
					*pMatchedData = Temp2;
					pMatchedData->pSub = Temp.pSub;
					pMatchedData->SubItemCnt = Temp.SubItemCnt;
					*pMatchedDataCompare = Temp;
					pMatchedDataCompare->pSub = Temp2.pSub; // Preserve the subitem chain while swapping candidates.
				}
				pPrevData = pMatchedDataCompare;
				pMatchedDataCompare = pMatchedDataCompare->pSub; // Advance to the next subitem.
			}
		}
	}
	else
		pMatchedData->Score = CalCulateScoreItem(pMatchedData);
}

void DhDiffLib::ReleaseSubItemList(MatachedDataType* pMatchedItem)
{
	MatachedDataType* pItem;
	MatachedDataType* pItemTmp;
	DataFragLinkType *pDataFragCur = NULL;
	DataFragLinkType *pDataFragTmp;

	pDataFragCur = pMatchedItem->pDataFragHead;

	while (pDataFragCur)
	{
		pDataFragTmp = pDataFragCur;
		pDataFragCur = pDataFragCur->pNext;
		delete pDataFragTmp->pData;
		delete pDataFragTmp;
	}

	pItem = pMatchedItem->pSub;
	while (pItem)
	{
		pItemTmp = pItem;
		pItem = pItem->pSub;

		pDataFragCur = pItemTmp->pDataFragHead;
		while (pDataFragCur)
		{
			pDataFragTmp = pDataFragCur;
			pDataFragCur = pDataFragCur->pNext;
			delete pDataFragTmp->pData;
			delete pDataFragTmp;
		}
		delete pItemTmp;
	}
	pMatchedItem->SubItemCnt = 0;
}

MatachedDataType *DhDiffLib::selection_sort_linked_list(MatachedDataType *head, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	struct MatachedDataType *t1, *t2, *t3;
	struct MatachedDataType *pre_t2 = NULL;
	struct MatachedDataType *head1;
	struct MatachedDataType *pre_head1 = NULL;

	t1 = head;
	head1 = head;
	if (head == NULL)
		printf("\nThe linked list is empty!");
	else
	{
		pre_t2 = t1;
		while ((t2 = t1->pNext) != NULL)
		{
			while (t2 != NULL)
			{
				t3 = t2->pNext;
				if (compare(t1, t2) > 0)
				{
					t2->pNext = t1;
					pre_t2->pNext = t3;
					t1 = t2;       // t1 = Node with smaller data
				}
				else
					pre_t2 = t2;
				t2 = t3;
			}  // end of ' while(t2 != NULL)'

			if (head == head1) // We want this action only for first pass of
			{                 // outer while() loop.Only initially, head = head1.
				head = t1;
			}  // end of 'if(head == head1)'
			else
			{
				pre_head1->pNext = t1;
			} // end of 'else'
			pre_head1 = t1;
			head1 = t1->pNext;

			t1 = t1->pNext;
			pre_t2 = t1;
		} // end of 'while( (t2 = t1 -> next)   !=   NULL)'

	}
	return head;
}    // end of 'Sort()'

MatachedDataType* DhDiffLib::insertion_sort_linked_list(MatachedDataType* head, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	MatachedDataType *t, *t1, *t2;
	MatachedDataType *pre_t = NULL;
	MatachedDataType *pre_t1 = NULL;
	boolean bchange;

	if (head == NULL)
		printf("\nThe linked list is empty!");
	else
	{
		pre_t1 = head;
		t1 = head->pNext;
		while (t1 != NULL)                         // This is i-loop(outer loop).
		{
			t2 = t1->pNext;
			bchange = FALSE;
			for (t = head; t != t1; t = t->pNext)   // This is j-loop(inner loop).
			{
				//if (t1->val  >  t->val)
				if (compare(t, t1) > 0)
				{
					if (t == head)
					{
						t1->pNext = t;
						pre_t1->pNext = t2;
						head = t1;
					}
					else
					{
						pre_t->pNext = t1;
						t1->pNext = t;
						pre_t1->pNext = t2;
					}
					bchange = TRUE;
					break;
				}  // end of 'if'
				pre_t = t;
			}    // end of outer 'for' loop
			if (!bchange)
				pre_t1 = t1;
			t1 = t2;
		}      // end of 'while'

	}         // end of 'else' of 'if(head == NULL)'
	return head;
}

MatachedDataType* DhDiffLib::SortedMerge(MatachedDataType* a, MatachedDataType* b, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	MatachedDataType* result = NULL;

	/* Base cases */
	if (a == NULL)
		return(b);
	else if (b == NULL)
		return(a);

	/* Pick either a or b, and recur */
	//	if (a->val <= b->val)
	if (compare(a, b) <= 0)

	{
		result = a;
		result->pNext = SortedMerge(a->pNext, b, compare);
	}
	else
	{
		result = b;
		result->pNext = SortedMerge(a, b->pNext, compare);
	}
	return(result);
}

void DhDiffLib::FrontBackSplit(MatachedDataType* source, MatachedDataType** frontRef, MatachedDataType** backRef)
{
	struct MatachedDataType* fast;
	struct MatachedDataType* slow;
	slow = source;
	fast = source->pNext;

	/* Advance 'fast' two nodes, and advance 'slow' one node */
	while (fast != NULL)
	{
		fast = fast->pNext;
		if (fast != NULL)
		{
			slow = slow->pNext;
			fast = fast->pNext;
		}
	}

	/* 'slow' is before the midpoint in the list, so split it in two
	at that point. */
	*frontRef = source;
	*backRef = slow->pNext;
	slow->pNext = NULL;
}

void DhDiffLib::merge_sort_linked_list(MatachedDataType** headRef, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	struct MatachedDataType* head = *headRef;
	struct MatachedDataType* a;
	struct MatachedDataType* b;

	/* Base case -- length 0 or 1 */
	if ((head == NULL) || (head->pNext == NULL))
	{
		return;
	}

	/* Split head into 'a' and 'b' sublists */
	FrontBackSplit(head, &a, &b);

	/* Recursively sort the sublists */
	merge_sort_linked_list(&a, compare);
	merge_sort_linked_list(&b, compare);

	/* answer = merge the two sorted lists together */
	*headRef = SortedMerge(a, b, compare);
}

void DhDiffLib::split(off_t *I, off_t *V, off_t start, off_t len, off_t h)
{
	off_t i, j, k, x, tmp, jj, kk;

	if (len<16) 
	{
		for (k = start; k<start + len; k += j) 
		{
			j = 1; 
			x = V[I[k] + h];
			for (i = 1; k + i<start + len; i++) 
			{
				if (V[I[k + i] + h]<x) 
				{
					x = V[I[k + i] + h];
					j = 0;
				};
				if (V[I[k + i] + h] == x) 
				{
					tmp = I[k + j]; I[k + j] = I[k + i]; I[k + i] = tmp;
					j++;
				};
			};
			for (i = 0; i<j; i++) 
				V[I[k + i]] = k + j - 1;
			if (j == 1) 
				I[k] = -1;
		};
		return;
	};

	x = V[I[start + len / 2] + h];
	jj = 0; 
	kk = 0;
	for (i = start; i<start + len; i++) 
	{
		if (V[I[i] + h]<x) 
			jj++;
		if (V[I[i] + h] == x) 
			kk++;
	};
	jj += start; 
	kk += jj;

	i = start; 
	j = 0; 
	k = 0;
	while (i<jj) 
	{
		if (V[I[i] + h]<x) 
		{
			i++;
		}
		else if (V[I[i] + h] == x) 
		{
			tmp = I[i]; 
			I[i] = I[jj + j]; 
			I[jj + j] = tmp;
			j++;
		}
		else 
		{
			tmp = I[i]; 
			I[i] = I[kk + k]; 
			I[kk + k] = tmp;
			k++;
		};
	};

	while (jj + j<kk) 
	{
		if (V[I[jj + j] + h] == x) 
		{
			j++;
		}
		else 
		{
			tmp = I[jj + j]; 
			I[jj + j] = I[kk + k]; 
			I[kk + k] = tmp;
			k++;
		};
	};

	if (jj>start) 
		split(I, V, start, jj - start, h);

	for (i = 0; i<kk - jj; i++) 
		V[I[jj + i]] = kk - 1;
	if (jj == kk - 1) 
		I[jj] = -1;

	if (start + len>kk) 
		split(I, V, kk, start + len - kk, h);
}

void DhDiffLib::qsufsort(off_t *I, off_t *V, u_char *old, off_t oldsize)
{
	off_t buckets[256];
	off_t i, h, len;

	for (i = 0; i<256; i++) 
		buckets[i] = 0;
	for (i = 0; i<oldsize; i++) 
		buckets[old[i]]++;
	for (i = 1; i<256; i++) 
		buckets[i] += buckets[i - 1];
	for (i = 255; i>0; i--) 
		buckets[i] = buckets[i - 1];
	buckets[0] = 0;

	for (i = 0; i<oldsize; i++) 
		I[++buckets[old[i]]] = i;
	I[0] = oldsize;
	for (i = 0; i<oldsize; i++) 
		V[i] = buckets[old[i]];
	V[oldsize] = 0;
	for (i = 1; i < 256; i++)
	{
		if (buckets[i] == buckets[i - 1] + 1)
			I[buckets[i]] = -1;
	}
	I[0] = -1;

	for (h = 1; I[0] != -(oldsize + 1); h += h) 
	{
		len = 0;
		for (i = 0; i<oldsize + 1;) 
		{
			if (I[i]<0) 
			{
				len -= I[i];
				i -= I[i];
			}
			else 
			{
				if (len) I[i - len] = -len;
				len = V[I[i]] + 1 - i;
				split(I, V, i, len, h);
				i += len;
				len = 0;
			};
		};
		if (len) 
			I[i - len] = -len;
	};

	for (i = 0; i<oldsize + 1; i++) 
		I[V[i]] = i;
}

off_t DhDiffLib::matchlen(u_char *old, off_t oldsize, u_char *pnew, off_t newbin_len)
{
	off_t i;

	for (i = 0; (i < oldsize) && (i < newbin_len); i++)
	{
		if (old[i] != pnew[i])
			break;
	}

	return i;
}

off_t DhDiffLib::search(off_t *I, u_char *old, off_t oldsize,u_char *pnew, off_t newbin_len, off_t st, off_t en, off_t *pos)
{
	off_t x, y;

	if (en - st<2) 
	{
		x = matchlen(old + I[st], oldsize - I[st], pnew, newbin_len);
		y = matchlen(old + I[en], oldsize - I[en], pnew, newbin_len);

		if (x>y) 
		{
			*pos = I[st];
			return x;
		}
		else 
		{
			*pos = I[en];
			return y;
		}
	};

	x = st + (en - st) / 2;
	if (memcmp(old + I[x], pnew, MIN(oldsize - I[x], newbin_len))<0) 
	{
		return search(I, old, oldsize, pnew, newbin_len, x, en, pos);
	}
	else 
	{
		return search(I, old, oldsize, pnew, newbin_len, st, x, pos);
	};
}

void DhDiffLib::offtout(off_t x, u_char *buf)
{
	off_t y;

	if (x<0) y = -x; else y = x;

	buf[0] = y % 256; y -= buf[0];
	y = y / 256; buf[1] = y % 256; y -= buf[1];
	y = y / 256; buf[2] = y % 256; y -= buf[2];
	y = y / 256; buf[3] = y % 256; y -= buf[3];
	y = y / 256; buf[4] = y % 256; y -= buf[4];
	y = y / 256; buf[5] = y % 256; y -= buf[5];
	y = y / 256; buf[6] = y % 256; y -= buf[6];
	y = y / 256; buf[7] = y % 256;

	if (x<0) 
		buf[7] |= 0x80;
}

void DhDiffLib::bsdiff_find(void(__cdecl *progressfunc)(int percent))
{
	int i; // Offset within the candidate match.
	unsigned int fragDataCnt = 0;
	unsigned int fragDataTotalLength = 0;
	unsigned int fragdatalen = 0;

	MatachedDataType MatchedData;
	MatachedDataType *pLastMatchedData = NULL;
	MatachedDataType *pSubItemList = NULL;

	MatachedDataType *pMatchedItemArrPullListCur = NULL;
	MatachedDataType *pMatchedItemArrPushListCur = NULL;
	MatachedDataType *pMatchedItemArrStayListCur = NULL;


	DataFragLinkType *DataFragOneByteListHead = NULL;
	DataFragLinkType *DataFragOneByteListCur = NULL;
	DataFragLinkType *DataFragOneByteListPrev = NULL;
	DataFragLinkType *DataFragOneByteListTemp = NULL;

	pMatchedItemArrPullList = NULL;
	pMatchedItemArrPushList = NULL;
	pMatchedItemArrStayList = NULL;

	off_t *I = NULL;
	off_t *V = NULL;;

	off_t scan, pos, len;
	off_t lastscan, lastpos, lastoffset;
	off_t oldscore, scsc;

	off_t s, Sf, lenf, Sb, lenb;
	off_t overlap, Ss, lens;


	if (((I = (off_t*)malloc((basebin_len + 1) * sizeof(off_t))) == NULL) || ((V = (off_t*)malloc((basebin_len + 1) * sizeof(off_t))) == NULL)) 
		err(1, NULL);

	qsufsort(I, V, pBaseBinBuf, basebin_len);
	free(V);

	scan = 0; 
	len = 0;
	lastscan = 0; 
	lastpos = 0; 
	lastoffset = 0;

	while (scan<newbin_len) 
	{
		oldscore = 0;

		for (scsc = scan += len; scan<newbin_len; scan++) 
		{
			if (scan >= 0x637E)
				int aaa = 0;


			if (scan >= 0x7fcA)
				int bbb = 0;


			len = search(I, pBaseBinBuf, basebin_len, pNewBinBuf + scan, newbin_len - scan,	0, basebin_len, &pos);

			for (; scsc < scan + len; scsc++)
			{
				if ((scsc + lastoffset < basebin_len) && (pBaseBinBuf[scsc + lastoffset] == pNewBinBuf[scsc]))
					oldscore++;
			}

			if (((len == oldscore) && (len != 0)) || (len>oldscore + 8))
				break;

			if ((scan + lastoffset<basebin_len) && (pBaseBinBuf[scan + lastoffset] == pNewBinBuf[scan]))
				oldscore--;
		};

		if ((len != oldscore) || (scan == newbin_len))
		{
			s = 0; 
			Sf = 0; 
			lenf = 0;
			for (i = 0; (lastscan + i < scan) && (lastpos + i < basebin_len);)
			{
				if (pBaseBinBuf[lastpos + i] == pNewBinBuf[lastscan + i])
					s++;
				i++;

				if (s * 2 - i > Sf * 2 - lenf)
				{
					Sf = s;
					lenf = i;
				}
				else
					int ddd = 0;
			};

			if (lenf == 0x1c50)
				int ccc = 0;

			lenb = 0;
			if (scan < newbin_len)
			{
				s = 0; Sb = 0;
				for (i = 1; (scan >= lastscan + i) && (pos >= i); i++)
				{
					if (pBaseBinBuf[pos - i] == pNewBinBuf[scan - i])
						s++;
					if (s * 2 - i > Sb * 2 - lenb)
					{
						Sb = s;
						lenb = i;
					};
				};
			};

			if (lastscan + lenf > scan - lenb)
			{
				overlap = (lastscan + lenf) - (scan - lenb);
				s = 0;
				Ss = 0;
				lens = 0;
				for (i = 0; i < overlap; i++)
				{
					if (pNewBinBuf[lastscan + lenf - overlap + i] == pBaseBinBuf[lastpos + lenf - overlap + i])
						s++;
					if (pNewBinBuf[scan - lenb + i] == pBaseBinBuf[pos - lenb + i])
						s--;
					if (s > Ss)
					{
						Ss = s;
						lens = i + 1;
					};
				};

				lenf += lens - overlap;
				lenb -= lens;
			}
			else if ((lastscan + lenf) != (scan - lenb))  //added by innobase
				lenf = scan - lenb - lastscan;

			DataFragOneByteListHead = NULL;
			DataFragOneByteListCur = NULL;

			if (lenf > MINIMUN_MATCH_CNT + 1)
			{
				fragDataTotalLength = 0;
				fragDataCnt = 0;
				for (i = 0; i < lenf; i++)
				{
					if (pNewBinBuf[lastscan + i] != pBaseBinBuf[lastpos + i])
					{
						// Start a fragment range for the differing bytes.
						if (DataFragOneByteListHead == NULL)
						{
							DataFragOneByteListHead = new DataFragLinkType;
							DataFragOneByteListCur = DataFragOneByteListHead;
							DataFragOneByteListPrev = NULL;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = lastscan + i;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + lastscan + i);
							fragDataCnt++;
							fragDataTotalLength++;
						}
						else if (DataFragOneByteListCur->Address + DataFragOneByteListCur->len + MINIMUM_DISTANCE_FRAG_DATA <= lastscan + i) // Start a new range when the gap justifies a separate fragment.
						{
							DataFragOneByteListPrev = DataFragOneByteListCur;
							DataFragOneByteListCur->pNext = new DataFragLinkType;
							DataFragOneByteListCur = DataFragOneByteListCur->pNext;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = lastscan + i;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + lastscan + i);
							fragDataCnt++;
							fragDataTotalLength++;
						}
						else // Extend the current range across a short gap.
						{
							fragdatalen = lastscan + i - (DataFragOneByteListCur->Address + DataFragOneByteListCur->len) + 1;
							DataFragOneByteListCur->pData = (unsigned char*)realloc(DataFragOneByteListCur->pData, DataFragOneByteListCur->len + fragdatalen);
							memcpy(DataFragOneByteListCur->pData + DataFragOneByteListCur->len, (unsigned char*)(pNewBinBuf + lastscan + i - fragdatalen + 1), fragdatalen);
							DataFragOneByteListCur->len += fragdatalen;
							fragDataTotalLength += fragdatalen;
						}
					}
				}
				MatchedData.MatchedLength = lenf;
				MatchedData.TargetOffset = lastscan;
				MatchedData.SourceOffset = lastpos;
				MatchedData.OriginalLen = lenf;
				MatchedData.pDataFragHead = DataFragOneByteListHead;
				MatchedData.FragDataCnt = fragDataCnt;
				MatchedData.FragDataLength = fragDataTotalLength;
				MatchedData.pSub = NULL;
				MatchedData.SubItemCnt = 0;

				MatchedData.Score = CalCulateScoreItem(&MatchedData);

				if (MatchedData.Score > 0) // Keep matches that reduce the encoded package size.
				{
					if (MatchedData.TargetOffset < MatchedData.SourceOffset)
					{
						if (pMatchedItemArrPullList == NULL)
						{
							pMatchedItemArrPullList = new MatachedDataType;
							pMatchedItemArrPullListCur = pMatchedItemArrPullList;
						}
						else
						{
							pMatchedItemArrPullListCur->pNext = new MatachedDataType;
							pMatchedItemArrPullListCur = pMatchedItemArrPullListCur->pNext;
						}
						*pMatchedItemArrPullListCur = MatchedData;
						pMatchedItemArrPullListCur->pNext = NULL;

					}
					else if (MatchedData.TargetOffset > MatchedData.SourceOffset)
					{
						if (pMatchedItemArrPushList == NULL)
						{
							pMatchedItemArrPushList = new MatachedDataType;
							pMatchedItemArrPushListCur = pMatchedItemArrPushList;
						}
						else
						{
							pMatchedItemArrPushListCur->pNext = new MatachedDataType;
							pMatchedItemArrPushListCur = pMatchedItemArrPushListCur->pNext;
						}
						*pMatchedItemArrPushListCur = MatchedData;
						pMatchedItemArrPushListCur->pNext = NULL;

					}
					else
					{
						if (pMatchedItemArrStayList == NULL)
						{
							pMatchedItemArrStayList = new MatachedDataType;
							pMatchedItemArrStayListCur = pMatchedItemArrStayList;
						}
						else
						{
							pMatchedItemArrStayListCur->pNext = new MatachedDataType;
							pMatchedItemArrStayListCur = pMatchedItemArrStayListCur->pNext;
						}
						*pMatchedItemArrStayListCur = MatchedData;
						pMatchedItemArrStayListCur->pNext = NULL;
					}
				}
				else
					ReleaseSubItemList(&MatchedData);
			}//	if (lenf > 0)


			lastscan = scan - lenb;
			lastpos = pos - lenb;
			lastoffset = pos - scan;

			if (progressfunc)
				progressfunc(newbin_len/newbin_len * 80);
		};
	};
	free(I);
}

