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


BOOL DhDiffLib::SetData(CString BaseFileStr, int basefileSize, CString NewFileStr, int newfileSize)
{
	if (basefileSize > 0xFFFF)
		return FALSE;
	if (newfileSize > 0xFFFF)
		return FALSE;
	pBaseBinBuf = (unsigned char*)BaseFileStr.GetBuffer(0);
	basebin_len = basefileSize;
	pNewBinBuf = (unsigned char*)NewFileStr.GetBuffer(0);
	newbin_len = newfileSize;
	return TRUE;

}
BOOL DhDiffLib::SetData(unsigned char* BaseBuf, int basefileSize, unsigned char* NewBuf, int newfileSize)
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
	CalculateOverLappedArea(&MatchedItemArrPull, &MatchedItemArrPush);
	if (bBebugInfoFileOut)
		SaveDebugInfo(1);

	QSortCArray(MatchedItemArrPush, CompareTargetAddressDecrease);
	QSortCArray(MatchedItemArrPull, CompareTargetAddressIncrease);

	SaveDiffPackageItems();

	MatchedItemArrStay.Append(MatchedItemArrPull);
	MatchedItemArrStay.Append(MatchedItemArrPush);

	QSortCArray(MatchedItemArrStay, CompareTargetAddressIncrease);

	SaveUpdatePackageItems();

}

void DhDiffLib::SetBZipCompress(BOOL set)
{
	bUseBzCompress = set;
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

BOOL DhDiffLib::SaveDiffPackage(CString PathStr)
{
	int offset;
	CString TargetFileName;
	CFile cf;
	offset = PathStr.ReverseFind('.');
	if (offset != -1)
		TargetFileName = PathStr + ".up";
	else
		TargetFileName = PathStr;
	if (!cf.Open(TargetFileName, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return FALSE;
	}
	cf.Write(pDiffOutPut, PackageDataLen);
	cf.Close();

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
	DataFragTypeOneByte *DataFragOneByteListHead = NULL;
	DataFragTypeOneByte *DataFragOneByteListCur = NULL;
	DataFragTypeOneByte *DataFragOneByteListPrev = NULL;
	DataFragTypeOneByte *DataFragOneByteListTemp = NULL;



	MatchedItemArrPush.RemoveAll();
	MatchedItemArrPull.RemoveAll();
	MatchedItemArrStay.RemoveAll();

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
					MatchedItemArrPull.Add(MatchedData);
				else if (MatchedData.TargetOffset > MatchedData.SourceOffset)
					MatchedItemArrPush.Add(MatchedData);
				else
					MatchedItemArrStay.Add(MatchedData);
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
void DhDiffLib::CalculateOverLappedArea(CArray<MatachedDataType, MatachedDataType&>*pWriteList, CArray<MatachedDataType, MatachedDataType&>*pOverlappedList)
{
	int widx;
	int oidx;
	int wListCnt;
	int oListCnt;
	MatachedDataType *wMatchedData;
	MatachedDataType *oMatchedData;
	DataFragTypeOneByte *pDataFragPrev;
	DataFragTypeOneByte *pDataFragCur;
	DataFragTypeOneByte *pDataFragTmp;

	wListCnt = pWriteList->GetCount();
	for (widx = wListCnt - 1; widx >= 0; widx--)
	{
		wMatchedData = pWriteList->GetData() + widx;
		oListCnt = pOverlappedList->GetCount();

		//oMatchedData = (MatachedDataType*)bsearch(wMatchedData, pOverlappedList, oListCnt, sizeof(MatachedDataType), OverlappedCompare);

		for (oidx = oListCnt - 1; oidx >= 0; oidx--)
		{
			oMatchedData = pOverlappedList->GetData() + oidx;

			if (oMatchedData->SourceOffset == 0x0342)
				int aaa = 0;

			if (wMatchedData->TargetOffset >= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength <= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // w 영역이 o 영역 안에 완전히 포함된 경우..
			{
				if (wMatchedData->TargetOffset == 0x0237)
					int aaa = 0;

				ReleaseSubItemList(wMatchedData);
				pWriteList->RemoveAt(widx);  //widx를 지운다..
				break;
			}
			else if (wMatchedData->TargetOffset <= oMatchedData->SourceOffset && wMatchedData->TargetOffset + wMatchedData->MatchedLength >= oMatchedData->SourceOffset + oMatchedData->MatchedLength) // o 영역이 w 영역 안에 완전히 포함된 경우..
			{
				if (oMatchedData->SourceOffset == 0x0342)
					int aaa = 0;

				ReleaseSubItemList(oMatchedData);
				pOverlappedList->RemoveAt(oidx);  //oidx를 지운다..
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
					if (oMatchedData->SourceOffset == 0x0342)
						int aaa = 0;

					ReleaseSubItemList(oMatchedData);
					pOverlappedList->RemoveAt(oidx);  //oidx를 지운다..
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
					pOverlappedList->RemoveAt(oidx);  //oidx를 지운다..
				}
			}
		}
	}
}
void DhDiffLib::SaveDiffPackageItems()
{
	int i;
	MatachedDataType MatchedData;
	DiffDataLen = 0;
	if (pDiffOutPut == NULL)
		pDiffOutPut = new unsigned char[newbin_len];
	else
	{
		delete pDiffOutPut;
		pDiffOutPut = NULL;
	}

	pDataDiff = (DataDiffType*)(pDiffOutPut + 2);

	for (i = 0; i < MatchedItemArrPull.GetCount(); i++)
	{
		MatchedData = MatchedItemArrPull.GetAt(i);
		pDataDiff->Address = MatchedData.TargetOffset;
		pDataDiff->Offset = MatchedData.SourceOffset;
		pDataDiff->Length = MatchedData.MatchedLength;
		pDataDiff = pDataDiff + 1;  // 다음 저장영역으로 이동..6 byte jump..
		DiffDataLen += sizeof(DataDiffType);
	}

	for (i = 0; i < MatchedItemArrPush.GetCount(); i++)
	{
		MatchedData = MatchedItemArrPush.GetAt(i);
		pDataDiff->Address = MatchedData.TargetOffset;
		pDataDiff->Offset = MatchedData.SourceOffset;
		pDataDiff->Length = MatchedData.MatchedLength;
		pDataDiff = pDataDiff + 1;  // 다음 저장영역으로 이동..6 byte jump..
		DiffDataLen += sizeof(DataDiffType);
	}
	*(unsigned short*)pDiffOutPut = DiffDataLen;
}


void DhDiffLib::SaveUpdatePackageItems()
{
	int i;
	int j;
	int k;
	unsigned short updatelen = 0;
	unsigned short StartAdd = 0;
	unsigned short Len = 0;
	CFileFind finder;
	CString StrTemp;
	CFile cf;
	CString TargetFileName;
	MatachedDataType* pMatchedData;

	DataFragTypeOneByte* pDataFragPacket;
	DataFragType *pDataFragPrev;


	pDataFrag = (DataFragType*)(pDiffOutPut + DiffDataLen + 4);
	updatelen = 0;
	/*
	for (i = 0; i < MatchedItemArrPull.GetCount(); i++)
	{
	MatchedData = MatchedItemArrPull.GetAt(i);
	pDataFragPacket = MatchedData.pDataFragHead;
	for (j = 0; j < MatchedData.FragDataCnt; j++)
	{
	pDataFrag->Address = pDataFragPacket->Address;
	pDataFrag->Length = pDataFragPacket->cnt;
	memcpy(pDataFrag->DataArr, pDataFragPacket->Data, pDataFragPacket->cnt);

	updatelen += (pDataFrag->Length + 4);
	pDataFragPacket = pDataFragPacket->pNext;
	pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length);
	}
	}

	for (i = 0; i < MatchedItemArrPush.GetCount(); i++)
	{
	MatchedData = MatchedItemArrPush.GetAt(i);
	pDataFragPacket = MatchedData.pDataFragHead;
	for (j = 0; j < MatchedData.FragDataCnt; j++)
	{
	pDataFrag->Address = pDataFragPacket->Address;
	pDataFrag->Length = pDataFragPacket->cnt;
	memcpy(pDataFrag->DataArr, pDataFragPacket->Data, pDataFragPacket->cnt);

	updatelen += (pDataFrag->Length + 4);
	pDataFragPacket = pDataFragPacket->pNext;
	pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length);

	}
	}
	*/
	pMatchedData = MatchedItemArrStay.GetData();

	for (i = 0; i < MatchedItemArrStay.GetCount(); i++)
	{
		pMatchedData = MatchedItemArrStay.GetData() + i;
		pDataFragPrev = NULL;
		if (pMatchedData->TargetOffset - StartAdd > 0)
		{
			k = 0;
			while (*(pDataFrag->DataArr + k) == *(pNewBinBuf + StartAdd + k))
			{
				k++;
			}
			pDataFrag->Address = StartAdd + k;
			pDataFrag->Length = pMatchedData->TargetOffset - (StartAdd + k);
			memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd + k, pDataFrag->Length - k);
			updatelen += (pDataFrag->Length - k + 4);
			pDataFragPrev = pDataFrag;
			pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length - k);
		}
		StartAdd = pMatchedData->TargetOffset + pMatchedData->MatchedLength;


		pDataFragPacket = pMatchedData->pDataFragHead;
		for (j = 0; j < pMatchedData->FragDataCnt; j++)
		{

#if 0 //matched item 사이의 frag와 matched item 내부의 frag가 붙어 있지 않게 MINIMUN_MATCH_CNT 를 설정했다..
			if (pDataFragPrev)
			{
				if (pDataFragPacket->Address - pMatchedData->TargetOffset  < MINIMUM_DISTANCE_FRAG_DATA) //matched item 사이의 frag와 matched item 내부의 frag가 붙어 있으면 합친다.
				{
					memcpy(pDataFragPrev->DataArr + pDataFragPrev->Length, pNewBinBuf + pMatchedData->TargetOffset, pDataFragPacket->Address + pDataFragPacket->len - pMatchedData->TargetOffset);
					pDataFragPrev->Length += (pDataFragPacket->Address + pDataFragPacket->len - pMatchedData->TargetOffset);

					updatelen += (pDataFragPacket->Address + pDataFragPacket->len - pMatchedData->TargetOffset);

					pDataFragPacket = pDataFragPacket->pNext;
					pDataFrag = (DataFragType*)(pDataFragPrev->DataArr + pDataFragPrev->Length);
					continue;
				}
				pDataFragPrev = NULL;
			}
#endif
			pDataFrag->Address = pDataFragPacket->Address;
			pDataFrag->Length = pDataFragPacket->len;
			memcpy(pDataFrag->DataArr, pDataFragPacket->pData, pDataFragPacket->len);

			updatelen += (pDataFrag->Length + 4);

			pDataFragPacket = pDataFragPacket->pNext;
			pDataFrag = (DataFragType*)(pDataFrag->DataArr + pDataFrag->Length);
		}

		ReleaseSubItemList(pMatchedData);
	}

	if (pMatchedData->TargetOffset + pMatchedData->MatchedLength < newbin_len)
	{
		pDataFrag->Address = StartAdd;
		pDataFrag->Length = newbin_len - (pMatchedData->TargetOffset + pMatchedData->MatchedLength);
		memcpy(pDataFrag->DataArr, pNewBinBuf + StartAdd, pDataFrag->Length);
		updatelen += (pDataFrag->Length + 4);
	}
	*(unsigned short*)(pDiffOutPut + DiffDataLen + 2) = updatelen;
	PackageDataLen = DiffDataLen + updatelen + 4;
#if 0
	offset = mStrPath.ReverseFind('.');
	TargetFileName = mStrPath.Mid(0, offset) + ".up";
#if 0
	i = 0;
	while (1)
	{
		if (!finder.FindFile(TargetFileName))
			break;
		i++;
		StrTemp.Format("(%d)", i);
		TargetFileName = mStrPath.Mid(0, offset) + StrTemp + ".up";
	}
#endif
	if (!cf.Open(TargetFileName, CFile::modeCreate | CFile::modeWrite))
	{
		AfxMessageBox(_T("File for write could not be opened"), MB_ICONERROR);
		return;
	}
	cf.Write(pDiffOutPut, DiffDataLen + updatelen + 4);
	cf.Close();
#endif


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
