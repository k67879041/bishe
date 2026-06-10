#include "bsp_25q.h"

#include "spi.h"

#include "main.h"

#include "stdio.h"


 
#include "string.h"

extern SPI_HandleTypeDef hspi1;

/**
  * @brief  W25Q16初始化
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_Init(void)
{
  uint32_t id = 0;
  W25Q16_ReadID(&id);
	
	if(id == 0XEF4015)
	{
	  printf("\r\nW25Q16CL id(0XEF4015) = %x ,25Q OK !" ,id);
	return 1;
	}
	else
	{
		printf("\r\nW25Q16CL id(0XEF4015) = %x ,25Q NOT OK !!!" ,id);
	return 0 ;
	}
	   
}

/**
  * @brief  读取JEDEC ID
  * @param  id: 读取到的ID值
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_ReadID(uint32_t *id)
{
  uint8_t txData[4] = {W25Q16_CMD_READ_JEDEC_ID, 0x00, 0x00, 0x00};
  uint8_t rxData[4] = {0};
  
  W25Q16_CS_LOW();
  HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(&hspi1, txData, rxData, 4, W25Q16_TIMEOUT);
  W25Q16_CS_HIGH();
  
  if(status == HAL_OK)
  {
    *id = (rxData[1] << 16) | (rxData[2] << 8) | rxData[3];
    return 1;
  }
  return 0;
}

/**
  * @brief  写使能
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_WriteEnable(void)
{
  uint8_t cmd = W25Q16_CMD_WRITE_ENABLE;
  
  W25Q16_CS_LOW();
  HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, &cmd, 1, W25Q16_TIMEOUT);
  W25Q16_CS_HIGH();
  
  return (status == HAL_OK) ? 1 : 0;
}

/**
  * @brief  等待写操作完成
  * @retval 成功: 1, 超时: 0
  */
uint8_t W25Q16_WaitForWriteComplete(void)
{
  uint8_t cmd = W25Q16_CMD_READ_STATUS_REG1;
  uint8_t status;
  uint32_t timeout = 0;
  
  do {
    W25Q16_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, W25Q16_TIMEOUT);
    HAL_SPI_Receive(&hspi1, &status, 1, W25Q16_TIMEOUT);
    W25Q16_CS_HIGH();
    
    timeout++;
    if(timeout > 1000000) //100000
		{
			printf("\r\n超时 ERR ")  ;
		return 0; // 超时
    }
		HAL_Delay(1);
  } while(status & 0x01); // 检查BUSY位
	
	
   printf("\r\nW25Q16_写入未超时，成功 ！   ")  ;
  return 1;
}

/**
  * @brief  扇区擦除(4KB)
  * @param  sectorAddr: 扇区地址
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_EraseSector(uint32_t sectorAddr)
{
  uint8_t cmd[4] = {
    W25Q16_CMD_SECTOR_ERASE,
    (uint8_t)(sectorAddr >> 16),
    (uint8_t)(sectorAddr >> 8),
    (uint8_t)(sectorAddr)
  };
  
  if(!W25Q16_WriteEnable()) 
	{
		printf("\r\nW25Q16_WriteEnable ERR ")  ;
	return 0;
  }
  W25Q16_CS_LOW();
  HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, cmd, 4, W25Q16_TIMEOUT);
  W25Q16_CS_HIGH();
  
  if(status != HAL_OK) 
	{
		printf("\r\nHAL_SPI_Transmit ERR ")  ;
	return 0;
  }
	
		printf("\r\nW25Q16擦除扇区%d 成功 ！ " , sectorAddr)  ;
  return W25Q16_WaitForWriteComplete();
}

/**
  * @brief  页编程(最大256字节)
  * @param  pData: 数据指针
  * @param  writeAddr: 写入地址
  * @param  size: 数据大小(不能超过256字节)
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_PageWrite(uint8_t *pData, uint32_t writeAddr, uint16_t size)
{
  if(size > W25Q16_PAGE_SIZE) return 0;
  
  uint8_t cmd[4] = {
    W25Q16_CMD_PAGE_PROGRAM,
    (uint8_t)(writeAddr >> 16),
    (uint8_t)(writeAddr >> 8),
    (uint8_t)(writeAddr)
  };
  
  if(!W25Q16_WriteEnable()) return 0;
  
  W25Q16_CS_LOW();
  
  // 发送写命令和地址
  if(HAL_SPI_Transmit(&hspi1, cmd, 4, W25Q16_TIMEOUT) != HAL_OK)
  {
    W25Q16_CS_HIGH();
    return 0;
  }
  
  // 发送数据
  if(HAL_SPI_Transmit(&hspi1, pData, size, W25Q16_TIMEOUT) != HAL_OK)
  {
    W25Q16_CS_HIGH();
    return 0;
  }
  
  W25Q16_CS_HIGH();
  
  return W25Q16_WaitForWriteComplete();
}

/**
  * @brief  连续写入数据(自动处理分页)
  * @param  pData: 数据指针
  * @param  writeAddr: 写入地址
  * @param  size: 数据大小
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_WriteData(uint8_t *pData, uint32_t writeAddr, uint32_t size)
{
  uint32_t currentAddr = writeAddr;
  uint32_t remainingSize = size;
  uint16_t chunkSize;
  
  while(remainingSize > 0)
  {
    // 计算当前页剩余空间
    uint32_t pageRemaining = W25Q16_PAGE_SIZE - (currentAddr % W25Q16_PAGE_SIZE);
    chunkSize = (remainingSize <= pageRemaining) ? remainingSize : pageRemaining;
    
    if(!W25Q16_PageWrite(pData, currentAddr, chunkSize))
      return 0;
    
    pData += chunkSize;
    currentAddr += chunkSize;
    remainingSize -= chunkSize;
  }
  
  return 1;
}

/**
  * @brief  读取数据
  * @param  pData: 数据缓冲区
  * @param  readAddr: 读取地址
  * @param  size: 数据大小
  * @retval 成功: 1, 失败: 0
  */
uint8_t W25Q16_ReadData(uint8_t *pData, uint32_t readAddr, uint32_t size)
{
  uint8_t cmd[4] = {
    W25Q16_CMD_READ_DATA,
    (uint8_t)(readAddr >> 16),
    (uint8_t)(readAddr >> 8),
    (uint8_t)(readAddr)
  };
  
  W25Q16_CS_LOW();
  
  // 发送读命令和地址
  if(HAL_SPI_Transmit(&hspi1, cmd, 4, W25Q16_TIMEOUT) != HAL_OK)
  {
    W25Q16_CS_HIGH();
    return 0;
  }
  
  // 接收数据
  if(HAL_SPI_Receive(&hspi1, pData, size, W25Q16_TIMEOUT) != HAL_OK)
  {
    W25Q16_CS_HIGH();
    return 0;
  }
  
  W25Q16_CS_HIGH();
  return 1;
}





 