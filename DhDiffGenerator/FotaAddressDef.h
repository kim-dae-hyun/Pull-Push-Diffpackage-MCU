#ifndef __FOTA_ADDRESS_DEF__
#define __FOTA_ADDRESS_DEF__

/***************************************************/

#define FOTA_SETTING_DATA_ADDRESS							0x4400
#define FOTA_BASE_IMAGE_VERSION_ADDRESS			FOTA_SETTING_DATA_ADDRESS
#define APP_RESET_ADDRESS											(FOTA_SETTING_DATA_ADDRESS + 0x02)
#define FOTA_STATUS_ADDRESS										(FOTA_SETTING_DATA_ADDRESS + 0x04)
#define FOTA_RESULT_ADDRESS										(FOTA_SETTING_DATA_ADDRESS + 0x05)
#define FOTA_SETTING_DATA_END									(FOTA_SETTING_DATA_ADDRESS + 0x0F)

#define METER_SETTING_DATA_ADDRESS						0x4410

/***************************************************/

#define LOG_DATA_START													0x4800
#define GAS_DATA_START													0x6800

/***************************************************/

#define MPU_BODER1_ADDRESS										0x7C00
#define BOOT_START_ADDRESS										MPU_BODER1_ADDRESS
#define APP_START_ADDRESS											0x8000
#define VECTOR_START_ADDRESS									0xFF80
#define RESET_VECTOR_ADDRESS									0xFFFE
#define VECTOR_END_ADDRESS										0xFFFF
#define APP_END_ADDRESS												0xFFFF

/***************************************************/

#define MPU_BODER2_ADDRESS										0x10000
#define DOWNLOAD_PACKAGE_START_ADDRESS			MPU_BODER2_ADDRESS
#define DOWNLOAD_PACKAGE_END_ADDRESS				0x14000
#define	DOWNLOAD_PACKAGE_MAX_SIZE						0x4000// 16k

#define FOTA_FULL_PACKAGE_IMAGE_MAX_SIZE        (APP_END_ADDRESS - BOOT_START_ADDRESS)

typedef enum
{
	DEVICE_FOTA_STATUS_NO_INIT =-1,
	DEVICE_FOTA_STATUS_INIT =0,
	DEVICE_FOTA_STATUS_IDLE_STANDBY =1,
	DEVICE_FOTA_STATUS_PROGRESS =2,
	DEVICE_FOTA_STATUS_FAILURE = 3,
	DEVICE_FOTA_STATUS_DOWNLOAD_COMPLETE = 9  //internal purpose only
}Device_FOTA_Status_Type;

typedef enum
{
	DEVICE_FOTA_RESULT_NO_INIT = -1,
	DEVICE_FOTA_RESULT_INIT =0,
	DEVICE_FOTA_RESULT_SUCCESS =1,
	DEVICE_FOTA_RESULT_NOT_ENOUGH_FLASH =2,
	DEVICE_FOTA_RESULT_OUT_OF_RAM = 3,
	DEVICE_FOTA_RESULT_CONNECTION_LOST = 4,
	DEVICE_FOTA_RESULT_INTEGRITY_FAILURE = 5,	
	DEVICE_FOTA_RESULT_UNSUPPORTED_PACKAGE = 6,	
	DEVICE_FOTA_RESULT_RESERVED = 7,
	DEVICE_FOTA_RESULT_UPDATE_FAILURE = 8	
}Device_FOTA_Result_Type;

// |CRC LEN(2)|CRC VAL(2)|BASE_VERSION(2)|TARGET_VERSION(2)|Reserved(8)
// |Shift_LEN(2)|Shift Data(shift_data_len)||FRAG_LEN(2)|Frag Data(Frag_Len).....



#pragma pack(1)
typedef struct
{
	unsigned short TargetAddress;
	unsigned short SourceAddress;
	unsigned short Length;
}FotaImagShiftType;

typedef struct
{
	unsigned short address;
	unsigned short length;
	unsigned char DataArr[1];
}FotaImagFragType;
typedef struct
{
	unsigned short crc_len;
	unsigned short crc_val;
	unsigned short base_ver;
	unsigned short target_ver;
	unsigned short new_app_rst;
	char reserved[6];
}FotaImagHeaderType; // 16byte 를 유지하자..
#define CRC_DATA_OFFSET		0x04

#pragma pack()

#endif
