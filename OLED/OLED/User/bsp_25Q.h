#ifndef  __BSP_25Q_H
#define  __BSP_25Q_H

#include "stm32f4xx_hal.h"


#define W25Q80 	0XEF13 	
#define W25Q16 	0XEF14
#define W25Q32 	0XEF15
#define W25Q64 	0XEF16
#define W25Q128	0XEF17

#define   W25Q16CL 0xEF4015
 

// W25Q16指令集 
#define W25Q16_CMD_WRITE_ENABLE      0x06
#define W25Q16_CMD_WRITE_DISABLE     0x04
#define W25Q16_CMD_READ_DATA         0x03
#define W25Q16_CMD_PAGE_PROGRAM      0x02
#define W25Q16_CMD_SECTOR_ERASE      0x20
#define W25Q16_CMD_CHIP_ERASE        0xC7
#define W25Q16_CMD_READ_JEDEC_ID     0x9F
#define W25Q16_CMD_READ_STATUS_REG1  0x05
#define W25Q16_CMD_READ_STATUS_REG2  0x35
#define W25Q16_CMD_WRITE_STATUS_REG  0x01

// W25Q16参数定义
#define W25Q16_PAGE_SIZE             256
#define W25Q16_SECTOR_SIZE           4096
#define W25Q16_TOTAL_SIZE            (2*1024*1024) // 2MB
#define W25Q16_TIMEOUT               1000

// 函数声明
uint8_t W25Q16_Init(void);
uint8_t W25Q16_ReadID(uint32_t *id);
uint8_t W25Q16_WriteEnable(void);
uint8_t W25Q16_WaitForWriteComplete(void);
uint8_t W25Q16_EraseSector(uint32_t sectorAddr);
uint8_t W25Q16_PageWrite(uint8_t *pData, uint32_t writeAddr, uint16_t size);
uint8_t W25Q16_ReadData(uint8_t *pData, uint32_t readAddr, uint32_t size);
uint8_t W25Q16_WriteData(uint8_t *pData, uint32_t writeAddr, uint32_t size);

// CS控制宏 
#define W25Q16_CS_LOW()    HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_RESET)
#define W25Q16_CS_HIGH()   HAL_GPIO_WritePin(SPI1_CS_GPIO_Port, SPI1_CS_Pin, GPIO_PIN_SET)

 

	
#endif
