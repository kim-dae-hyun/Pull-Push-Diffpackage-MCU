#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include "DhDiffLib.h"
#include "..\bzlib\bzlib.h"
/*
This fils impelmented Dhdiff generage algorithm
Creator: innobase@lginnotek.com
V1.0 : 2017.11.21 first create
*/

typedef unsigned char u_char;
void err(char a, char* format, char* param)
{
	printf(format, param);
	exit(1);
}
void err(char a, char* format)
{
	printf(format);
	exit(1);
}
template<class T>
void QSortCArray(T& t, int(__cdecl *compare)(const void *elem1, const void *elem2))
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

int CompareTargetAddressDecrease(const void *elem1, const void *elem2)
{
	MatachedDataType* p1 = (MatachedDataType*)elem1;
	MatachedDataType* p2 = (MatachedDataType*)elem2;
	return (p2->TargetOffset - p1->TargetOffset);
}


static int OverlappedCompare(const void *arg1, const void *arg2)
{
	const MatachedDataType *data1 = (const MatachedDataType*)arg1;
	const MatachedDataType *data2 = (const MatachedDataType*)arg2;
	///TODO...bsearch 알고리즘을 적용 하는 방안..
}
DhDiffLib::DhDiffLib()
{
	pDiffOutPut = NULL;

}
DhDiffLib::~DhDiffLib()
{
	if (pDiffOutPut)
	{
		delete pDiffOutPut;
		pDiffOutPut = NULL;
	}
}


BOOL DhDiffLib::SetData(unsigned char* BaseBuf, unsigned short basefileSize, unsigned char* NewBuf, unsigned short newfileSize)
{
	if (basefileSize > 0xFFFF)
		return FALSE;
	if (newfileSize > 0xFFFF)
		return FALSE;
	if (BaseBuf == NULL)
		return FALSE;
	if (NewBuf == NULL)
		return FALSE;
	pBaseBinBuf = BaseBuf;
	basebin_len = basefileSize;
	pNewBinBuf = NewBuf;
	newbin_len = newfileSize;
	return TRUE;
}

void DhDiffLib::SetDebugInfoFileOut(BOOL set)
{
	bBebugInfoFileOut = set;
}
void DhDiffLib::GenerateDiffPackage()
{
	my_memfind();
	if(bBebugInfoFileOut)
		SaveDebugInfo(0);
	CalculateOverLappedArea(pMatchedItemArrPullList, pMatchedItemArrPushList);
	if (bBebugInfoFileOut)
		SaveDebugInfo(1);

	pMatchedItemArrPullList = insertion_sort_linked_list(pMatchedItemArrPullList, CompareTargetAddressIncrease);
	pMatchedItemArrPushList = insertion_sort_linked_list(pMatchedItemArrPushList, CompareTargetAddressDecrease);

	SaveDiffPackageItems();

	pMatchedItemArrStayList = MatchedItemArrCombine(pMatchedItemArrStayList, pMatchedItemArrPullList);
	pMatchedItemArrStayList = MatchedItemArrCombine(pMatchedItemArrStayList, pMatchedItemArrPushList);

	insertion_sort_linked_list(pMatchedItemArrStayList, CompareTargetAddressIncrease);

	SaveUpdatePackageItems();

}

void DhDiffLib::SetBZipCompress(BOOL set)
{
	bUseBzCompress = set;
}

MatachedDataType* DhDiffLib::MatchedItemArrCombine(MatachedDataType* pBase, MatachedDataType* pAdd)
{
	MatachedDataType* pMatchedDataCur;
	pMatchedDataCur = pBase;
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

unsigned short DhDiffLib::GetDiffPackageBufLen()
{
	if (pDiffOutPut)
		return PackageDataLen;
	else
		return 0;
}



BOOL DhDiffLib::SaveDiffPackage(char* PathStr)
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
void DhDiffLib::my_memfind()
{
	int i; //s1과 s2를 비교할 때 서로 같은 문자열의 개수를 저장할 변수
	int j;
	int k;
	int mismatchcnt;
	int MatchedCnt;
	int fragDataCnt;
	int fragDataTotalLength;
	int Prevfragdatalen = 0;
	int fragdatalen;

	MatachedDataType MatchedData;
	MatachedDataType PrevMatchedData;
	MatachedDataType *pLastMatchedData = NULL;
	MatachedDataType *pSubItemList = NULL;

	MatachedDataType *pMatchedItemArrPullListCur = NULL;
	MatachedDataType *pMatchedItemArrPushListCur = NULL;
	MatachedDataType *pMatchedItemArrStayListCur = NULL;



	DataFragTypeOneByte *DataFragOneByteListHead = NULL;
	DataFragTypeOneByte *DataFragOneByteListCur = NULL;
	DataFragTypeOneByte *DataFragOneByteListPrev = NULL;
	DataFragTypeOneByte *DataFragOneByteListTemp = NULL;

	pMatchedItemArrPullList = NULL;
	pMatchedItemArrPushList = NULL;
	pMatchedItemArrStayList = NULL;



	ZeroMemory(&PrevMatchedData, sizeof(MatachedDataType));

	DataFragOneByteListHead = DataFragOneByteListCur = NULL;

	for (k = 0; k < newbin_len;)
	{
		MatchedCnt = 0;
		ZeroMemory(&MatchedData, sizeof(MatachedDataType));
		for (i = 0; i < basebin_len;)
		{
			mismatchcnt = 0;
			fragDataCnt = 0;
			fragDataTotalLength = 0;

			if (*(pBaseBinBuf + i) == *(pNewBinBuf + k)) //검색어의 첫글자와 검색대상의 문자가 서로 같으면
			{
				//검색대상과 검색어가 일치하는 길이 만큼 i증가
				j = 0;
				while (1)
				{
					j++;
					if (*(pBaseBinBuf + i + j) != *(pNewBinBuf + k + j))
					{
						if (j < MINIMUN_MATCH_CNT) //최초 MINIMUN_MATCH_CNT 이상 하지 않으면 다음 데이타로 넘긴다.
						{
							break;
						}
						mismatchcnt++;
						if (mismatchcnt >= MAX_MISMATCH_CNT)
						{
							if (DataFragOneByteListCur)
							{
								if (DataFragOneByteListCur->len < MAX_MISMATCH_CNT)
								{
									fragDataTotalLength -= DataFragOneByteListCur->len;

									fragDataCnt--;
									delete DataFragOneByteListCur->pData;
									delete DataFragOneByteListCur;
									DataFragOneByteListCur = NULL;
									if (DataFragOneByteListPrev)
										DataFragOneByteListPrev->pNext = NULL;
									else //cur 이 head 라는 의미임..cur(head)을 지웠으니.. head는 null로 해줘야 함..
										DataFragOneByteListHead = NULL;
								}
								else
								{
									fragDataTotalLength -= DataFragOneByteListCur->len;

									if (Prevfragdatalen)
										DataFragOneByteListCur->len -= (Prevfragdatalen - 1 + MAX_MISMATCH_CNT - 1);
									else
										DataFragOneByteListCur->len -= (MAX_MISMATCH_CNT - 1);

									fragDataTotalLength += DataFragOneByteListCur->len;

								}
							}

							break;
						}
						//중간에 다른 Frag 데이타 저장하기..
						if (DataFragOneByteListHead == NULL)
						{
							DataFragOneByteListHead = new DataFragTypeOneByte;
							DataFragOneByteListCur = DataFragOneByteListHead;
							DataFragOneByteListPrev = NULL;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = k + j;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + k + j);
							fragDataCnt++;
							Prevfragdatalen = 0;
							fragDataTotalLength++;
						}
						else if (DataFragOneByteListCur->Address + DataFragOneByteListCur->len + MINIMUM_DISTANCE_FRAG_DATA <= k + j) //연결되어 있지 않으면..
						{
							DataFragOneByteListPrev = DataFragOneByteListCur;
							DataFragOneByteListCur->pNext = new DataFragTypeOneByte;
							DataFragOneByteListCur = DataFragOneByteListCur->pNext;

							DataFragOneByteListCur->pNext = NULL;
							DataFragOneByteListCur->len = 1;
							DataFragOneByteListCur->Address = k + j;
							DataFragOneByteListCur->pData = (unsigned char*)malloc(1);
							DataFragOneByteListCur->pData[0] = *(unsigned char*)(pNewBinBuf + k + j);
							fragDataCnt++;
							Prevfragdatalen = 0;
							fragDataTotalLength++;
						}
						else //연결되어 있는 경우..
						{
							fragdatalen = k + j - (DataFragOneByteListCur->Address + DataFragOneByteListCur->len) + 1;
							DataFragOneByteListCur->pData = (unsigned char*)realloc(DataFragOneByteListCur->pData, DataFragOneByteListCur->len + fragdatalen);
							memcpy(DataFragOneByteListCur->pData + DataFragOneByteListCur->len, (unsigned char*)(pNewBinBuf + k + j - fragdatalen + 1), fragdatalen);
							if (fragdatalen >1)
								Prevfragdatalen = fragdatalen;
							DataFragOneByteListCur->len += fragdatalen;
							fragDataTotalLength += fragdatalen;
						}
					}
					else
					{
						//mismatchcnt--;
						//if (mismatchcnt < 0)
						mismatchcnt = 0;
					}

					if (i + j >= basebin_len)
					{
						j += (MAX_MISMATCH_CNT - 1);
						break;
					}
					if (k + j >= newbin_len)
					{
						j += (MAX_MISMATCH_CNT - 1);
						break;
					}
				}//while(1)

				if (j >= BASE_IMG_WINDOW_SIZE)//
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

					pSubItemList->MatchedLength = j - MAX_MISMATCH_CNT + 1;
					pSubItemList->SourceOffset = i;
					pSubItemList->TargetOffset = k;
					pSubItemList->AdjustedLen = 0;
					pSubItemList->pDataFragHead = DataFragOneByteListHead;
					pSubItemList->FragDataCnt = fragDataCnt;
					pSubItemList->FragDataLength = fragDataTotalLength;

					MatchedData.SubItemCnt = MatchedCnt - 1;
					DataFragOneByteListHead = NULL;
					DataFragOneByteListCur = NULL;
					i += (j - MAX_MISMATCH_CNT + 1);
				}//if (j >= BASE_IMG_WINDOW_SIZE + MAX_MISMATCH_CNT)//
				else
				{
					while (DataFragOneByteListHead) //
					{
						DataFragOneByteListTemp = DataFragOneByteListHead;
						DataFragOneByteListHead = DataFragOneByteListHead->pNext;
						delete DataFragOneByteListTemp->pData;
						delete DataFragOneByteListTemp;
					}
					DataFragOneByteListHead = NULL;
					DataFragOneByteListCur = NULL;
				}
				i++;
			}//if (*(pBaseBinBuf + i) == *(pNewBinBuf + k)) //검색어의 첫글자와 검색대상의 문자가 서로 같으면
			else
				i++;
		}
		CalculateScoreAndSelectMaxScore(&MatchedData);

		if (MatchedData.MatchedLength > BASE_IMG_WINDOW_SIZE)
		{
			if (MatchedData.Score> 0)//All Defag로 할지 Matched 데이타를 쓸지 결정하고, Defag데이타를 정리한다.	//	if (MatchedData.MatchedLength > BASE_IMG_WINDOW_SIZE + MAX_MISMATCH_CNT)//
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
		}
		else
		{
			ReleaseSubItemList(&MatchedData);
			k++;
		}
	}//loop _new bin

}


void DhDiffLib::SaveDebugInfo(int index)
{
	int j;
	CString CStrTemp;
	CString CStrOut("");
	CFile cf;
	DataFragTypeOneByte *DataFragOneByteListTemp = NULL;
	MatachedDataType *pMatchedItemArrPullListCur = NULL;
	MatachedDataType *pMatchedItemArrPushListCur = NULL;
	MatachedDataType *pMatchedItemArrStayListCur = NULL;
	CString fnamestr;


	pMatchedItemArrPullListCur = pMatchedItemArrPullList;

	while(pMatchedItemArrPullListCur)
	{
		CStrTemp.Format("T:%04X S:%04X L:%04X Adj:%02X FargCnd:%d FragLen:%d Score:%d\r\n", pMatchedItemArrPullListCur->TargetOffset, pMatchedItemArrPullListCur->SourceOffset, pMatchedItemArrPullListCur->MatchedLength, pMatchedItemArrPullListCur->AdjustedLen, pMatchedItemArrPullListCur->FragDataCnt, pMatchedItemArrPullListCur->FragDataLength, pMatchedItemArrPullListCur->Score);
		CStrOut += CStrTemp;
		DataFragOneByteListTemp = pMatchedItemArrPullListCur->pDataFragHead;
		while (DataFragOneByteListTemp)
		{
			CStrTemp.Format("A:%04X L:%d D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len);
			CStrOut += CStrTemp;
			for (j = 0; j < DataFragOneByteListTemp->len; j++)
			{
				CStrTemp.Format("%02X ", DataFragOneByteListTemp->pData[j]);
				CStrOut += CStrTemp;
			}
			CStrOut += "\r\n";
			DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
		}
		pMatchedItemArrPullListCur = pMatchedItemArrPullListCur->pNext;
	}
	fnamestr.Format("debugmatch_pull%d.txt", index);
	if (!cf.Open(fnamestr, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return;
	}
	cf.Write(CStrOut, CStrOut.GetLength());
	cf.Close();

	CStrOut.Empty();
	pMatchedItemArrPushListCur = pMatchedItemArrPushList;
	while(pMatchedItemArrPushListCur)
	{
		CStrTemp.Format("T:%04X S:%04X L:%04X Adj:%02X FargCnd:%d FragLen:%d Score:%d\r\n", pMatchedItemArrPushListCur->TargetOffset, pMatchedItemArrPushListCur->SourceOffset, pMatchedItemArrPushListCur->MatchedLength, pMatchedItemArrPushListCur->AdjustedLen, pMatchedItemArrPushListCur->FragDataCnt, pMatchedItemArrPushListCur->FragDataLength, pMatchedItemArrPushListCur->Score);
		CStrOut += CStrTemp;
		DataFragOneByteListTemp = pMatchedItemArrPushListCur->pDataFragHead;
		while (DataFragOneByteListTemp)
			//		while (0)
		{
			CStrTemp.Format("A:%04X L:%d D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len);
			CStrOut += CStrTemp;
			for (j = 0; j < DataFragOneByteListTemp->len; j++)
			{
				CStrTemp.Format("%02X ", DataFragOneByteListTemp->pData[j]);
				CStrOut += CStrTemp;
			}
			CStrOut += "\r\n";
			DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
		}
		pMatchedItemArrPushListCur = pMatchedItemArrPushListCur->pNext;
	}

	fnamestr.Format("debugmatch_push%d.txt", index);
	if (!cf.Open(fnamestr, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return;
	}
	cf.Write(CStrOut, CStrOut.GetLength());
	cf.Close();


	CStrOut.Empty();
	pMatchedItemArrStayListCur = pMatchedItemArrStayList;
	while(pMatchedItemArrStayListCur)
	{
		CStrTemp.Format("T:%04X S:%04X L:%04X Adj:%02X FargCnd:%d FragLen:%d Score:%d\r\n", pMatchedItemArrStayListCur->TargetOffset, pMatchedItemArrStayListCur->SourceOffset, pMatchedItemArrStayListCur->MatchedLength, pMatchedItemArrStayListCur->AdjustedLen, pMatchedItemArrStayListCur->FragDataCnt, pMatchedItemArrStayListCur->FragDataLength, pMatchedItemArrStayListCur->Score);
		CStrOut += CStrTemp;
		DataFragOneByteListTemp = pMatchedItemArrStayListCur->pDataFragHead;
		while (DataFragOneByteListTemp)
		{
			CStrTemp.Format("A:%04X L:%d D:", DataFragOneByteListTemp->Address, DataFragOneByteListTemp->len);
			CStrOut += CStrTemp;
			for (j = 0; j < DataFragOneByteListTemp->len; j++)
			{
				CStrTemp.Format("%02X ", DataFragOneByteListTemp->pData[j]);
				CStrOut += CStrTemp;
			}
			CStrOut += "\r\n";
			DataFragOneByteListTemp = DataFragOneByteListTemp->pNext;
		}
		pMatchedItemArrStayListCur = pMatchedItemArrStayListCur->pNext;
	}

	fnamestr.Format("debugmatch_stay%d.txt", index);
	if (!cf.Open(fnamestr, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return;
	}
	cf.Write(CStrOut, CStrOut.GetLength());
	cf.Close();
}


int DhDiffLib::CalCulateScoreItem(MatachedDataType *pMatchedData)
{

	int AllFragDataLen = 0;
	int CombineDataLen = 0;
	int Partialfragdatalen = 0;

	Partialfragdatalen = pMatchedData->FragDataCnt * (FRAG_DATA_HEAD_LEN + 1) + (pMatchedData->FragDataLength - pMatchedData->FragDataCnt);

	AllFragDataLen = FRAG_DATA_HEAD_LEN + pMatchedData->MatchedLength;
	CombineDataLen = sizeof(DataDiffType) + Partialfragdatalen;

	return AllFragDataLen - CombineDataLen; //Matched Data를 활용할 경우 All Frag로 덮어 쓰는 경우 보다 이득을 보는 Byte 수..

}
void DhDiffLib::CalculateOverLappedArea(MatachedDataType *pWriteList, MatachedDataType *pOverlappedList)
{
	MatachedDataType *wMatchedData;
	MatachedDataType *wMatchedDataPrev;

	MatachedDataType *oMatchedData;
	MatachedDataType *oMatchedDataPrev;

	DataFragTypeOneByte *pDataFragPrev;
	DataFragTypeOneByte *pDataFragCur;
	DataFragTypeOneByte *pDataFragTmp;


	wMatchedData = pWriteList;
	wMatchedDataPrev = NULL;

	while (wMatchedData)	//먼저 불필요한 pWriteList를 지운다..
	{
		oMatchedData = pOverlappedList;
		oMatchedDataPrev = NULL;
		while (oMatchedData)
		{
			if (wMatchedData->TargetOffset >= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength <= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // w 영역이 o 영역 안에 완전히 포함된 경우..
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
			wMatchedData = pWriteList;
		else
			wMatchedData = wMatchedData->pNext;
	}

	wMatchedData = pWriteList;
	wMatchedDataPrev = NULL;

	while(wMatchedData)
	{
		oMatchedData = pOverlappedList;
		oMatchedDataPrev = NULL;
		while (oMatchedData)
		{
			if (wMatchedData->TargetOffset <= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength >= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // o 영역이 w 영역 안에 완전히 포함된 경우..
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
			else if (wMatchedData->TargetOffset > oMatchedData->SourceOffset && wMatchedData->TargetOffset <= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // w 영역의 start add만 o영역 안에 부분 포함된 경우.
			{
				oMatchedData->AdjustedLen = oMatchedData->MatchedLength - (wMatchedData->TargetOffset - oMatchedData->SourceOffset);
				oMatchedData->MatchedLength = wMatchedData->TargetOffset - oMatchedData->SourceOffset;
				pDataFragCur = oMatchedData->pDataFragHead;
				pDataFragPrev = NULL;
				while (pDataFragCur)
				{
					if (pDataFragCur->Address >= oMatchedData->TargetOffset + oMatchedData->MatchedLength)// 완전히 밖에 있는 경우..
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
					else if (pDataFragCur->Address < oMatchedData->TargetOffset + oMatchedData->MatchedLength && pDataFragCur->Address + pDataFragCur->len  > oMatchedData->TargetOffset + oMatchedData->MatchedLength) //중간에 걸쳐 있는 경우..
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
			else if (wMatchedData->TargetOffset + wMatchedData->MatchedLength >= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength < oMatchedData->SourceOffset + oMatchedData->MatchedLength) // w 영역의 end add만 o영역 안에 부분 포함된 경우.
			{
				oMatchedData->AdjustedLen = wMatchedData->TargetOffset + wMatchedData->MatchedLength - oMatchedData->SourceOffset;
				oMatchedData->MatchedLength = oMatchedData->SourceOffset + oMatchedData->MatchedLength - (wMatchedData->TargetOffset + wMatchedData->MatchedLength);
				oMatchedData->TargetOffset += (wMatchedData->TargetOffset + wMatchedData->MatchedLength - oMatchedData->SourceOffset);
				oMatchedData->SourceOffset = wMatchedData->TargetOffset + wMatchedData->MatchedLength;

				pDataFragCur = oMatchedData->pDataFragHead;
				pDataFragPrev = NULL;
				while (pDataFragCur)
				{
					if (pDataFragCur->Address + pDataFragCur->len <= oMatchedData->TargetOffset)// 완전히 밖에 있는 경우..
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
					else if (pDataFragCur->Address < oMatchedData->TargetOffset && pDataFragCur->Address + pDataFragCur->len  > oMatchedData->TargetOffset) //중간에 걸쳐 있는 경우..
					{
						oMatchedData->FragDataLength -= (oMatchedData->TargetOffset - pDataFragCur->Address);
						pDataFragCur->len = pDataFragCur->Address + pDataFragCur->len - oMatchedData->TargetOffset;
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

	pMatchedItemArrPullList = pWriteList;
	pMatchedItemArrPushList = pOverlappedList;
}
void DhDiffLib::SaveDiffPackageItems()
{
	MatachedDataType *pMatchedDataCur;

	DiffDataLen = 0;
	if (pDiffOutPut == NULL)
		pDiffOutPut = new unsigned char[newbin_len + basebin_len + 5*sizeof(short)];
	else
	{
		delete pDiffOutPut;
		pDiffOutPut = new unsigned char[newbin_len + basebin_len + 5 * sizeof(short)];
	}

	pDataDiff = (DataDiffType*)(pDiffOutPut + sizeof(short));

	pMatchedDataCur = pMatchedItemArrPullList;

	while(pMatchedDataCur)
	{
		pDataDiff->Address = pMatchedDataCur->TargetOffset;
		pDataDiff->Offset = pMatchedDataCur->SourceOffset;
		pDataDiff->Length = pMatchedDataCur->MatchedLength;
		pDataDiff = pDataDiff + 1;  // 다음 저장영역으로 이동..6 byte jump..
		DiffDataLen += sizeof(DataDiffType);
		pMatchedDataCur = pMatchedDataCur->pNext;
	}

	pMatchedDataCur = pMatchedItemArrPushList;
	while (pMatchedDataCur)
	{
		pDataDiff->Address = pMatchedDataCur->TargetOffset;
		pDataDiff->Offset = pMatchedDataCur->SourceOffset;
		pDataDiff->Length = pMatchedDataCur->MatchedLength;
		pDataDiff = pDataDiff + 1;  // 다음 저장영역으로 이동..6 byte jump..
		DiffDataLen += sizeof(DataDiffType);
		pMatchedDataCur = pMatchedDataCur->pNext;
	}
	*(unsigned short*)pDiffOutPut = DiffDataLen;
}


void DhDiffLib::SaveUpdatePackageItems()
{
	int j;
	int k;
	unsigned short StartAdd = 0;
	unsigned short Len = 0;
	MatachedDataType* pMatchedDataCur;
	MatachedDataType* pMatchedDataTemp;

	DataFragTypeOneByte* pDataFragPacket;
	DataFragType *pDataFragPrev;

	if (bBebugInfoFileOut)
		SaveDebugInfo(3);

	pDataFrag = (DataFragType*)(pDiffOutPut + DiffDataLen + sizeof(short)+sizeof(short));
	UpdateDataLen = 0;

	pMatchedDataCur = pMatchedItemArrStayList;
	if (pMatchedDataCur == NULL) //일치되는게 하나도 없을 경우..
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
		pDataFragPrev = NULL;
		if (pMatchedDataCur->TargetOffset - StartAdd > 0)
		{
			k = 0;
			while (*(pDataFrag->DataArr + k) == *(pNewBinBuf + StartAdd + k))// diff package 사이의 값이며 이 값이 같은 값이 있을 경우에는 skip 한다..
			{
				k++;
			}
			pDataFrag->Address = StartAdd + k;
			pDataFrag->Length = pMatchedDataCur->TargetOffset - (StartAdd + k);
			memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd + k, pDataFrag->Length - k);
			UpdateDataLen += (pDataFrag->Length - k + sizeof(short) + sizeof(short));
			pDataFragPrev = pDataFrag;
			pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length - k);
		}
		StartAdd = pMatchedDataCur->TargetOffset + pMatchedDataCur->MatchedLength;


		pDataFragPacket = pMatchedDataCur->pDataFragHead;
		for (j = 0; j < pMatchedDataCur->FragDataCnt; j++)
		{
			pDataFrag->Address = pDataFragPacket->Address;
			pDataFrag->Length = pDataFragPacket->len;
			memcpy(pDataFrag->DataArr, pDataFragPacket->pData, pDataFragPacket->len);

			UpdateDataLen += (pDataFrag->Length + sizeof(short) + sizeof(short));

			pDataFragPacket = pDataFragPacket->pNext;
			pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length);
		}

		if (pMatchedDataCur->pNext == NULL)//마지막 아이템이면..
		{
			if (StartAdd < newbin_len)
			{
				k = 0;
				while (*(pBaseBinBuf + StartAdd + k) == *(pNewBinBuf + StartAdd + k))
				{
					k++;
				}
				if (StartAdd + k < newbin_len)
				{
					pDataFrag->Address = StartAdd + k;
					pDataFrag->Length = newbin_len - (StartAdd + k);
					memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd + k, pDataFrag->Length - k);
					UpdateDataLen += (pDataFrag->Length - k + sizeof(short) + sizeof(short));
				}
			}
		}

		pMatchedDataTemp = pMatchedDataCur;
		pMatchedDataCur = pMatchedDataCur->pNext;
		ReleaseSubItemList(pMatchedDataTemp);
		delete pMatchedDataTemp;
	}

	*(unsigned short*)(pDiffOutPut + DiffDataLen + sizeof(short)) = UpdateDataLen;
	PackageDataLen = DiffDataLen + UpdateDataLen + sizeof(short)+sizeof(short);
}


void DhDiffLib::CalculateScoreAndSelectMaxScore(MatachedDataType* pMatchedData)
{
	MatachedDataType* pMatchedDataCompare;
	MatachedDataType* pPrevData;
	MatachedDataType* pMatchedDataTemp;
	MatachedDataType  Temp;
	MatachedDataType  Temp2;
	DataFragTypeOneByte *pDataFragCur;
	DataFragTypeOneByte *pDataFragTmp;

	if (pMatchedData->SubItemCnt >= 1)
	{
		pMatchedDataCompare = pMatchedData->pSub;
		pPrevData = pMatchedData;

		while (pMatchedDataCompare)
		{
			pMatchedData->Score = CalCulateScoreItem(pMatchedData);
			pMatchedDataCompare->Score = CalCulateScoreItem(pMatchedDataCompare);

			if (pMatchedData->Score <pMatchedDataCompare->Score) //sub 가 main 보다 클 경우.. main으로 복사하고 sub를 delete
			{
				while (pMatchedData->pSub != pMatchedDataCompare)////이전에 main 보다 작았던 sub는 지운다..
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
				//main branch 에 복사하고 compared item은 지운다..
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

				//SubItemCnt 는 유지한다..
				pMatchedData->SubItemCnt = Temp.SubItemCnt - 1;
				pMatchedDataCompare = pMatchedData->pSub; //다음 비교는 main 의 sub와..
				pPrevData = pMatchedData;
			}
			else if (pMatchedData->Score > pMatchedDataCompare->Score) // main 이 클 경우..
			{
				pMatchedDataTemp = pMatchedDataCompare;
				pPrevData->pSub = pMatchedDataCompare->pSub;
				pMatchedDataCompare = pMatchedDataCompare->pSub; //다음 sub와 비교 한다..

				pDataFragCur = pMatchedDataTemp->pDataFragHead;
				while (pDataFragCur)
				{
					pDataFragTmp = pDataFragCur;
					pDataFragCur = pDataFragCur->pNext;
					delete pDataFragTmp->pData;
					delete pDataFragTmp;
				}
				delete pMatchedDataTemp;  //비교했던 놈은 지운다..
				pMatchedData->SubItemCnt--;
			}
			else //같을 경우..
			{
				if (pMatchedDataCompare->TargetOffset - pMatchedDataCompare->SourceOffset == 0) //동일한 주소가 있으면 그것을 우선 순위로 올린다.
				{
					Temp = *pMatchedData;
					Temp2 = *pMatchedDataCompare;
					*pMatchedData = Temp2;
					pMatchedData->pSub = Temp.pSub;
					pMatchedData->SubItemCnt = Temp.SubItemCnt;
					*pMatchedDataCompare = Temp;
					pMatchedDataCompare->pSub = Temp2.pSub; //psub 는 유지해야 한다.. 바뀌면 무한 루프에 빠짐...
				}
				pPrevData = pMatchedDataCompare;
				pMatchedDataCompare = pMatchedDataCompare->pSub; //다음 sub와 비교 한다..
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
	DataFragTypeOneByte *pDataFragCur = NULL;
	DataFragTypeOneByte *pDataFragTmp;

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
	struct MatachedDataType *t, *t1, *t2, *t3;
	struct MatachedDataType *head1;
	t1 = head;
	head1 = head;
	if (head == NULL)
		printf("\nThe linked list is empty!");
	else
	{
		while ((t2 = t1->pNext) != NULL)
		{
			while (t2 != NULL)
			{
				t3 = t2->pNext;
				if (compare(t1, t2) > 0)
				{
					t2->pNext = t1;
					for (t = t1; t->pNext != t2; t = t->pNext);

					t->pNext = t3;
					t1 = t2;       // t1 = Node with smaller data
					t2 = t3;       // t2 = Node to be compared with t1
				}  // end of 'if'
				else
				{
					// t1 = t1;       // That is,no change in t1.
					t2 = t3;
				}
			}  // end of ' while(t2 != NULL)'

			if (head == head1) // We want this action only for first pass of
			{                 // outer while() loop.Only initially, head = head1.
				head = t1;
				head1 = t1->pNext;
			}  // end of 'if(head == head1)'
			else
			{
				for (t = head; t->pNext != head1; t = t->pNext);

				t->pNext = t1;
				head1 = t1->pNext;
			} // end of 'else'

			t1 = t1->pNext;
		} // end of 'while( (t2 = t1 -> next)   !=   NULL)'

	}   // end of 'else' of 'if(head == NULL)'
	return head;
}    // end of 'Sort()'

MatachedDataType* DhDiffLib::insertion_sort_linked_list(MatachedDataType* head, int(__cdecl *compare)(const void *elem1, const void *elem2))
{
	struct MatachedDataType *t, *t1, *t2, *tt;
	if (head == NULL)
		printf("\nThe linked list is empty!");
	else
	{
		t1 = head->pNext;
		while (t1 != NULL)                         // This is i-loop(outer loop).
		{
			t2 = t1->pNext;
			for (t = head; t != t1; t = t->pNext)   // This is j-loop(inner loop).
			{
				if (compare(t, t1) > 0)
				{
					t1->pNext = t;
					for (tt = head; tt->pNext != t1; tt = tt->pNext); //end of for loop in 'if'

					tt->pNext = t2;
					if (t == head)
						head = t1;  // There is only one statement in this 'if'.
					else  // i.e.,'if(t != head)'
					{
						for (tt = head; tt->pNext != t; tt = tt->pNext);

						tt->pNext = t1;
					}
					break;
				}  // end of 'if'
			}    // end of outer 'for' loop
			t1 = t2;
		}      // end of 'while'

	}        // end of 'else' of 'if(head == NULL)'
	return head;
}         // end of 'Sort_method2()'
