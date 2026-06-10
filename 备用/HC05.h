#ifndef __HC05_H
#define __HC05_H

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define HC05_UART huart1                     // 使用串口1
#define HC05_BAUDRATE 38400                  // 与模块配置一致

// 初始化HC-05（串口已配置好）
void HC05_Init(UART_HandleTypeDef *huart);

// 发送AT命令并等待"OK"响应（返回true表示成功）
bool HC05_SendAT(const char *cmd, char *response, uint16_t respSize, uint32_t timeoutMs);

// 新增：AT通信测试函数（修复FunMain缺失的函数）
bool HC05_TestCommunication(void);

// 获取模块版本信息（结果存入version字符串，建议长度≥32）
bool HC05_GetVersion(char *version);

// 扫描周围蓝牙设备，获取第一个设备的地址（格式：XX:XX:XX:XX:XX:XX）
// 返回true表示扫描到设备，地址存入addr（至少18字节）
bool HC05_ScanFirstDevice(char *addr);

// 退出扫描模式（取消查询）
void HC05_CancelInquiry(void);

// 扫描所有设备并去重
uint8_t HC05_ScanAllDevicesWithDeduplication(void);
uint8_t HC05_GetScannedDeviceCount(void);
bool HC05_GetScannedDeviceMac(uint8_t index, char *mac_buf);

#endif

