#include "stdafx.h"
#include "CRCLib.h"


CCRCLib::CCRCLib()
{
}


CCRCLib::~CCRCLib()
{
}

/* generate the table of CRC remainders for all possible bytes */



void CCRCLib::gen_crc32_table()
{
	register int i, j;
	register unsigned long crc_accum;
	for (i = 0; i< 256; i++)
	{
		crc_accum = ((unsigned long)i << 24);

		for (j = 0; j<8; j++)
		{
			if (crc_accum & 0x80000000L)
				crc_accum = (crc_accum << 1) ^ POLYNOMIAL32;
			else
				crc_accum = (crc_accum << 1);
		}
		crc_table32[i] = crc_accum;

		// printf("0x%08X, ",crc_accum);
		// if(i%4 == 3)
		//	 printf("\n");
	}
	return;
}


void CCRCLib::gen_crc16_table()
{
	unsigned short k;
	unsigned short crc;
	unsigned short bits;
	unsigned short i;
	unsigned short crcin;
	for (i = 0; i <= 255; i++)
	{
		crcin = 1;
		//	val = 0;
		crc = 0;
		bits = 8;
		k = (((crcin >> 8) ^ i) & 255) << 8;
		do
		{
			if ((crc ^ k) & 0x8000)
				crc = (crc << 1) ^ POLYNOMIAL16;
			else
				crc <<= 1;
			k <<= 1;
		} while (--bits);
		crc_table16[i] = crc;
		//printf("0x%04X, ",crc);
		//if(i%4 == 3)
		//	printf("\n");
		//return((crcin << 8) ^ crc);
	}
}


/*
*	===== CalcCRC16Words =====
*			Calculate the CRC for a buffer of 16-bit words.  Supports both
*	Little and Big Endian formats using conditional compilation.
*			Note: minimum count is 1 (0 case not handled)
*/

word CCRCLib::CalcCRC16Words(unsigned int count, short *buffer)
{
	int crc = 0;
	do {
		int value = *buffer++;
#ifdef _BIG_ENDIAN
		crc = ByteCRC16(value >> 8, crc);
		crc = ByteCRC16(value, crc);
#else
		crc = ByteCRC16(value, crc);
		crc = ByteCRC16(value >> 8, crc);
#endif
	} while (--count);
	return (CRC16)crc;
}


/*
*	===== CalcCRC16Bytes =====
*			Calculate the CRC for a buffer of 8-bit words.
*			Note: minimum count is 1 (0 case not handled)
*/
word CCRCLib::CalcCRC16Bytes(unsigned int count, char *buffer)
{
	int crc = 0;
	do
	{
		int value = *buffer++;
		crc = ByteCRC16(value, crc);
	} while (--count);
	return crc;
}



/* update the CRC on the data block one byte at a time */




uint32 CCRCLib::CalcCRC32Bytes(char *data_blk_ptr, int data_blk_size)
{
	register int j;
	uint32 crc = 0;

	for (j = 0; j<data_blk_size; j++)
	{
		int value = *data_blk_ptr++;
		crc = ByteCRC32(value, crc);
	}
	return crc;
}

uint32 CCRCLib::CalcCRC32Words(word *data_blk_ptr, int data_blk_size)
{
	register int j;
	uint32 crc = 0;

	for (j = 0; j<data_blk_size; j++)
	{
		int value = *data_blk_ptr++;

#ifdef _BIG_ENDIAN
		crc = ByteCRC32(value >> 8, crc);
		crc = ByteCRC32(value, crc);
#else
		crc = ByteCRC32(value, crc);
		crc = ByteCRC32(value >> 8, crc);
#endif


	}
	return crc;
}

unsigned short CCRCLib::fast_crc16(unsigned short sum, unsigned char *p, unsigned short len)
{
	while (len--)
		sum = ccitt_16Table[(sum >> 8) ^ *p++] ^ (sum << 8);
	return sum;
}


unsigned short CCRCLib::CRC_Check(unsigned char *ary, unsigned char len, unsigned short Residue)
{
	unsigned short crc;
	unsigned char i, j;
	crc = 0xFFFF;
	for (i = 0; i<len; i++, ary++)
	{
		crc = ((unsigned short)*ary << 8) ^ crc;
		for (j = 0; j<8; j++)
		{
			if (crc & 0x8000)
				crc = (crc << 1) ^ 0x1021;
			else
				crc <<= 1;
		}
	}
	return (crc ^ Residue);
}
