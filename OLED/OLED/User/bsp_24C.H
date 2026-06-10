#ifndef __BSP_24C_H
#define __BSP_24C_H

#include "stm32f4xx_hal.h"

// 24C系列器件地址定义（A2,A1,A0引脚接地时）
#define EEPROM_24C02_ADDR 0xA0  // 24C02 (2Kbit, 256字节)
#define EEPROM_24C04_ADDR 0xA0  // 24C04 (4Kbit, 512字节)
#define EEPROM_24C08_ADDR 0xA0  // 24C08 (8Kbit, 1K字节)
#define EEPROM_24C16_ADDR 0xA0  // 24C16 (16Kbit, 2K字节)
#define EEPROM_24C32_ADDR 0xA0  // 24C32 (32Kbit, 4K字节)
#define EEPROM_24C64_ADDR 0xA0  // 24C64 (64Kbit, 8K字节)
#define EEPROM_24C128_ADDR 0xA0 // 24C128 (128Kbit, 16K字节)
#define EEPROM_24C256_ADDR 0xA0 // 24C256 (256Kbit, 32K字节)

// 根据实际使用的EEPROM型号选择
#define EEPROM_I2C_ADDR EEPROM_24C02_ADDR
#define EEPROM_PAGE_SIZE 8 // 24C256的页大小是64字节
#define EEPROM_SIZE 256    // 24C256总大小32K字节

// 函数声明
void EEPROM_24C02_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef EEPROM_24C02_WriteByte(uint8_t mem_addr, uint8_t data);
HAL_StatusTypeDef EEPROM_24C02_ReadByte(uint8_t mem_addr, uint8_t *data);
HAL_StatusTypeDef EEPROM_24C02_WritePage(uint8_t mem_addr, uint8_t *data, uint8_t size);
HAL_StatusTypeDef EEPROM_24C02_ReadBuffer(uint8_t mem_addr, uint8_t *data, uint16_t size);
HAL_StatusTypeDef EEPROM_24C02_WriteBuffer(uint8_t mem_addr, uint8_t *data, uint16_t size);
uint8_t EEPROM_24C02_IsReady(void);
void EEPROM_24C02_Test(void);

// 函数声明
void EEPROM_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef EEPROM_WriteByte(uint16_t mem_addr, uint8_t data);
HAL_StatusTypeDef EEPROM_ReadByte(uint16_t mem_addr, uint8_t *data);
HAL_StatusTypeDef EEPROM_WritePage(uint16_t mem_addr, uint8_t *data, uint16_t size);
HAL_StatusTypeDef EEPROM_ReadBuffer(uint16_t mem_addr, uint8_t *data, uint16_t size);
HAL_StatusTypeDef EEPROM_WriteBuffer(uint16_t mem_addr, uint8_t *data, uint16_t size);
uint8_t EEPROM_IsReady(void);
void EEPROM_Test(void);

#endif /* __EEPROM_24C_H */
