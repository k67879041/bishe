#include "bsp_24c.h"

#include "stdio.h"

#include <string.h>

// I2C句柄指针
static I2C_HandleTypeDef *hi2c_eeprom = NULL;

void EEPROM_24C02_Init(I2C_HandleTypeDef *hi2c)
{
    hi2c_eeprom = hi2c;
}

/**
 * @brief  检查EEPROM是否就绪
 */
uint8_t EEPROM_24C02_IsReady(void)
{
    return (HAL_I2C_IsDeviceReady(hi2c_eeprom, EEPROM_I2C_ADDR, 1, 100) == HAL_OK);
}

/**
 * @brief  等待EEPROM写入完成
 */
static HAL_StatusTypeDef EEPROM_24C02_WaitForWriteComplete(uint32_t timeout)
{
    uint32_t tickstart = HAL_GetTick();

    while (HAL_I2C_IsDeviceReady(hi2c_eeprom, EEPROM_I2C_ADDR, 1, timeout) != HAL_OK)
    {
        if ((HAL_GetTick() - tickstart) > timeout)
        {
            return HAL_TIMEOUT;
        }
        HAL_Delay(1);
    }
    return HAL_OK;
}

/**
 * @brief  写入单个字节到EEPROM（24C02使用1字节地址）
 */
HAL_StatusTypeDef EEPROM_24C02_WriteByte(uint8_t mem_addr, uint8_t data)
{
    uint8_t buffer[2]; // 只需要2字节：地址 + 数据
    HAL_StatusTypeDef status;

    // 24C02只需要1字节地址
    buffer[0] = mem_addr; // 地址低字节（唯一地址字节）
    buffer[1] = data;     // 数据

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, buffer, 2, 100);

    if (status == HAL_OK)
    {
        return EEPROM_24C02_WaitForWriteComplete(100);
    }

    return status;
}

/**
 * @brief  从EEPROM读取单个字节（24C02使用1字节地址）
 */
HAL_StatusTypeDef EEPROM_24C02_ReadByte(uint8_t mem_addr, uint8_t *data)
{
    HAL_StatusTypeDef status;

    // 先发送1字节地址
    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, &mem_addr, 1, 100);
    if (status != HAL_OK)
    {
        return status;
    }

    // 然后读取数据
    return HAL_I2C_Master_Receive(hi2c_eeprom, EEPROM_I2C_ADDR, data, 1, 100);
}

/**
 * @brief  写入一页数据到EEPROM（页大小8字节）
 */
HAL_StatusTypeDef EEPROM_24C02_WritePage(uint8_t mem_addr, uint8_t *data, uint8_t size)
{
    uint8_t buffer[EEPROM_PAGE_SIZE + 1]; // 地址1字节 + 数据
    HAL_StatusTypeDef status;

    // 检查参数
    if (size > EEPROM_PAGE_SIZE)
    {
        return HAL_ERROR;
    }

    // 检查地址是否页对齐（24C02页边界：0,8,16,24,...）
    if ((mem_addr % EEPROM_PAGE_SIZE) + size > EEPROM_PAGE_SIZE)
    {
        return HAL_ERROR; // 跨页写入，需要使用缓冲写入函数
    }

    // 检查地址是否超出范围（24C02只有256字节）
    if (mem_addr + size > EEPROM_SIZE)
    {
        return HAL_ERROR;
    }

    // 构建发送缓冲区：1字节地址 + 数据
    buffer[0] = mem_addr;           // 1字节地址
    memcpy(&buffer[1], data, size); // 数据

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, buffer, size + 1, 100);

    if (status == HAL_OK)
    {
        return EEPROM_24C02_WaitForWriteComplete(100);
    }

    return status;
}

/**
 * @brief  从EEPROM读取数据缓冲区
 */
HAL_StatusTypeDef EEPROM_24C02_ReadBuffer(uint8_t mem_addr, uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status;

    // 检查地址范围
    if (mem_addr + size > EEPROM_SIZE)
    {
        return HAL_ERROR;
    }

    // 先发送1字节地址
    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, &mem_addr, 1, 100);
    if (status != HAL_OK)
    {
        return status;
    }

    // 然后读取数据
    return HAL_I2C_Master_Receive(hi2c_eeprom, EEPROM_I2C_ADDR, data, size, 100);
}

/**
 * @brief  写入数据缓冲区到EEPROM（自动处理跨页写入）
 */
HAL_StatusTypeDef EEPROM_24C02_WriteBuffer(uint8_t mem_addr, uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status = HAL_OK;
    uint8_t bytes_to_write;
    uint8_t current_addr = mem_addr;
    uint16_t bytes_written = 0;

    // 检查地址范围
    if (mem_addr + size > EEPROM_SIZE)
    {
        return HAL_ERROR;
    }

    while (bytes_written < size)
    {
        // 计算当前页剩余空间
        bytes_to_write = EEPROM_PAGE_SIZE - (current_addr % EEPROM_PAGE_SIZE);

        // 确保不超过请求的大小
        if (bytes_to_write > (size - bytes_written))
        {
            bytes_to_write = size - bytes_written;
        }

        // 使用页写入函数
        status = EEPROM_24C02_WritePage(current_addr, &data[bytes_written], bytes_to_write);
        if (status != HAL_OK)
        {
            break;
        }

        current_addr += bytes_to_write;
        bytes_written += bytes_to_write;
    }

    return status;
}

void EEPROM_24C02_Test(void)
{
    uint8_t write_data[16];
    uint8_t read_data[16];
    uint8_t i;
    HAL_StatusTypeDef status;

    printf("=== EEPROM 24C02 Test ===\r\n");

    // 1. 检查EEPROM是否就绪
    if (!EEPROM_24C02_IsReady())
    {
        printf("EEPROM not ready!\r\n");
        return;
    }
    printf("EEPROM is ready.\r\n");

    // 2. 单字节写入/读取测试
    printf("Testing single byte write/read...\r\n");
    status = EEPROM_24C02_WriteByte(0x00, 0xAA);
    if (status == HAL_OK)
    {
        uint8_t read_byte;
        status = EEPROM_24C02_ReadByte(0x00, &read_byte);
        if (status == HAL_OK && read_byte == 0xAA)
        {
            printf("Single byte test: PASS (0x%02X)\r\n", read_byte);
        }
        else
        {
            printf("Single byte test: FAIL\r\n");
        }
    }

    // 3. 页写入测试（24C02页大小8字节）
    printf("Testing page write/read...\r\n");
    for (i = 0; i < 8; i++)
    {
        write_data[i] = i + 0x10;
    }

    status = EEPROM_24C02_WritePage(0x20, write_data, 8);
    if (status == HAL_OK)
    {
        status = EEPROM_24C02_ReadBuffer(0x20, read_data, 8);
        if (status == HAL_OK && memcmp(write_data, read_data, 8) == 0)
        {
            printf("Page write test: PASS\r\n");
        }
        else
        {
            printf("Page write test: FAIL\r\n");
        }
    }

    // 4. 跨页写入测试
    printf("Testing cross-page write/read...\r\n");
    for (i = 0; i < 12; i++)
    {
        write_data[i] = 0xFF - i;
    }

    // 从页边界开始写入，测试跨页处理（地址0x38，距离页边界0x40还有8字节）
    status = EEPROM_24C02_WriteBuffer(0x38, write_data, 12);
    if (status == HAL_OK)
    {
        status = EEPROM_24C02_ReadBuffer(0x38, read_data, 12);
        if (status == HAL_OK && memcmp(write_data, read_data, 12) == 0)
        {
            printf("Cross-page write test: PASS\r\n");
        }
        else
        {
            printf("Cross-page write test: FAIL\r\n");
        }
    }

    printf("=== EEPROM 24C02 Test Complete ===\r\n");
}

/**
 * @brief  EEPROM初始化
 * @param  hi2c: I2C句柄指针
 * @retval None
 */
void EEPROM_Init(I2C_HandleTypeDef *hi2c)
{
    hi2c_eeprom = hi2c;
}

/**
 * @brief  检查EEPROM是否就绪
 * @retval HAL status: 就绪返回HAL_OK，忙返回HAL_BUSY
 */
uint8_t EEPROM_IsReady(void)
{
    return (HAL_I2C_IsDeviceReady(hi2c_eeprom, EEPROM_I2C_ADDR, 1, 100) == HAL_OK);
}

/**
 * @brief  等待EEPROM写入完成
 * @param  timeout: 超时时间(ms)
 * @retval HAL status
 */
static HAL_StatusTypeDef EEPROM_WaitForWriteComplete(uint32_t timeout)
{
    uint32_t tickstart = HAL_GetTick();

    // 轮询方式等待ACK
    while (HAL_I2C_IsDeviceReady(hi2c_eeprom, EEPROM_I2C_ADDR, 1, timeout) != HAL_OK)
    {
        if ((HAL_GetTick() - tickstart) > timeout)
        {
            return HAL_TIMEOUT;
        }
        HAL_Delay(1);
    }
    return HAL_OK;
}

/**
 * @brief  写入单个字节到EEPROM
 * @param  mem_addr: EEPROM内存地址
 * @param  data: 要写入的数据
 * @retval HAL status
 */
HAL_StatusTypeDef EEPROM_WriteByte(uint16_t mem_addr, uint8_t data)
{
    uint8_t buffer[3];
    HAL_StatusTypeDef status;

    // 对于大于16Kbit的EEPROM，需要发送2字节地址
    buffer[0] = (mem_addr >> 8) & 0xFF; // 地址高字节
    buffer[1] = mem_addr & 0xFF;        // 地址低字节
    buffer[2] = data;                   // 数据

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, buffer, 3, 100);

    if (status == HAL_OK)
    {
        // 等待写入完成
        return EEPROM_WaitForWriteComplete(100);
    }

    return status;
}

/**
 * @brief  从EEPROM读取单个字节
 * @param  mem_addr: EEPROM内存地址
 * @param  data: 读取的数据指针
 * @retval HAL status
 */
HAL_StatusTypeDef EEPROM_ReadByte(uint16_t mem_addr, uint8_t *data)
{
    uint8_t addr_buffer[2];
    HAL_StatusTypeDef status;

    // 先发送地址
    addr_buffer[0] = (mem_addr >> 8) & 0xFF; // 地址高字节
    addr_buffer[1] = mem_addr & 0xFF;        // 地址低字节

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, addr_buffer, 2, 100);
    if (status != HAL_OK)
    {
        return status;
    }

    // 然后读取数据
    return HAL_I2C_Master_Receive(hi2c_eeprom, EEPROM_I2C_ADDR, data, 1, 100);
}

/**
 * @brief  写入一页数据到EEPROM（页写入，效率最高）
 * @param  mem_addr: 起始地址（必须页对齐）
 * @param  data: 数据缓冲区指针
 * @param  size: 数据大小（不能超过页大小）
 * @retval HAL status
 */
HAL_StatusTypeDef EEPROM_WritePage(uint16_t mem_addr, uint8_t *data, uint16_t size)
{
    uint8_t buffer[EEPROM_PAGE_SIZE + 2];
    HAL_StatusTypeDef status;

    // 检查参数
    if (size > EEPROM_PAGE_SIZE)
    {
        return HAL_ERROR;
    }

    // 检查地址是否页对齐
    if ((mem_addr % EEPROM_PAGE_SIZE) + size > EEPROM_PAGE_SIZE)
    {
        return HAL_ERROR; // 跨页写入，需要使用缓冲写入函数
    }

    // 构建发送缓冲区：地址 + 数据
    buffer[0] = (mem_addr >> 8) & 0xFF; // 地址高字节
    buffer[1] = mem_addr & 0xFF;        // 地址低字节
    memcpy(&buffer[2], data, size);     // 数据

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, buffer, size + 2, 100);

    if (status == HAL_OK)
    {
        return EEPROM_WaitForWriteComplete(100);
    }

    return status;
}

/**
 * @brief  从EEPROM读取数据缓冲区
 * @param  mem_addr: 起始地址
 * @param  data: 数据缓冲区指针
 * @param  size: 要读取的数据大小
 * @retval HAL status
 */
HAL_StatusTypeDef EEPROM_ReadBuffer(uint16_t mem_addr, uint8_t *data, uint16_t size)
{
    uint8_t addr_buffer[2];
    HAL_StatusTypeDef status;

    // 先发送地址
    addr_buffer[0] = (mem_addr >> 8) & 0xFF; // 地址高字节
    addr_buffer[1] = mem_addr & 0xFF;        // 地址低字节

    status = HAL_I2C_Master_Transmit(hi2c_eeprom, EEPROM_I2C_ADDR, addr_buffer, 2, 100);
    if (status != HAL_OK)
    {
        return status;
    }

    // 然后读取数据
    return HAL_I2C_Master_Receive(hi2c_eeprom, EEPROM_I2C_ADDR, data, size, 100);
}

/**
 * @brief  写入数据缓冲区到EEPROM（自动处理跨页写入）
 * @param  mem_addr: 起始地址
 * @param  data: 数据缓冲区指针
 * @param  size: 要写入的数据大小
 * @retval HAL status
 */
HAL_StatusTypeDef EEPROM_WriteBuffer(uint16_t mem_addr, uint8_t *data, uint16_t size)
{
    HAL_StatusTypeDef status = HAL_OK;
    uint16_t bytes_to_write;
    uint16_t current_addr = mem_addr;
    uint16_t bytes_written = 0;

    while (bytes_written < size)
    {
        // 计算当前页剩余空间
        bytes_to_write = EEPROM_PAGE_SIZE - (current_addr % EEPROM_PAGE_SIZE);

        // 确保不超过请求的大小
        if (bytes_to_write > (size - bytes_written))
        {
            bytes_to_write = size - bytes_written;
        }

        // 使用页写入函数
        status = EEPROM_WritePage(current_addr, &data[bytes_written], bytes_to_write);
        if (status != HAL_OK)
        {
            break;
        }

        current_addr += bytes_to_write;
        bytes_written += bytes_to_write;
    }

    return status;
}

/**
 * @brief  EEPROM测试函数
 * @retval None
 */
void EEPROM_Test(void)
{
    uint8_t write_data[32];
    uint8_t read_data[32];
    uint16_t i;
    HAL_StatusTypeDef status;

    // 1. 检查EEPROM是否就绪
    if (!EEPROM_IsReady())
    {
        printf("EEPROM not ready!\r\n");
        return;
    }
    printf("EEPROM is ready.\r\n");

    // 2. 单字节写入/读取测试
    printf("Testing single byte write/read...\r\n");
    status = EEPROM_WriteByte(0x0000, 0xAA);
    if (status == HAL_OK)
    {
        uint8_t read_byte;
        status = EEPROM_ReadByte(0x0000, &read_byte);
        if (status == HAL_OK && read_byte == 0xAA)
        {
            printf("Single byte test: PASS (0x%02X)\r\n", read_byte);
        }
        else
        {
            printf("Single byte test: FAIL\r\n");
        }
    }

    // 3. 页写入测试
    printf("Testing page write/read...\r\n");
    for (i = 0; i < 32; i++)
    {
        write_data[i] = i + 0x10;
    }

    status = EEPROM_WritePage(0x0100, write_data, 32);
    if (status == HAL_OK)
    {
        status = EEPROM_ReadBuffer(0x0100, read_data, 32);
        if (status == HAL_OK && memcmp(write_data, read_data, 32) == 0)
        {
            printf("Page write test: PASS\r\n");
        }
        else
        {
            printf("Page write test: FAIL\r\n");
        }
    }

    // 4. 跨页写入测试
    printf("Testing cross-page write/read...\r\n");
    for (i = 0; i < 20; i++)
    {
        write_data[i] = 0xFF - i;
    }

    // 从页边界开始写入，测试跨页处理
    status = EEPROM_WriteBuffer(EEPROM_PAGE_SIZE - 4, write_data, 20);
    if (status == HAL_OK)
    {
        status = EEPROM_ReadBuffer(EEPROM_PAGE_SIZE - 4, read_data, 20);
        if (status == HAL_OK && memcmp(write_data, read_data, 20) == 0)
        {
            printf("Cross-page write test: PASS\r\n");
        }
        else
        {
            printf("Cross-page write test: FAIL\r\n");
        }
    }

    printf("=== EEPROM Test Complete ===\r\n");
}
