#ifndef __HC05_H
#define __HC05_H

#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* 硬件配置定义 */
#define HC05_UART_HANDLE    huart1
#define HC05_KEY_GPIO_PORT  GPIOA
#define HC05_KEY_GPIO_PIN   GPIO_PIN_1

/* 蓝牙基础设备信息结构体 */
typedef struct {
    uint8_t mac[6];        // 标准6字节MAC地址
    uint32_t device_class; // 设备类
    int8_t rssi;           // 信号强度 (dBm)
    uint8_t is_valid;      // 该条目是否有效
} BluetoothDevice_t;

/* 完整蓝牙设备信息结构体（含格式化地址字符串） */
typedef struct {
    BluetoothDevice_t base;  // 基础设备信息
    char address[18];        // 标准MAC地址字符串: XX:XX:XX:XX:XX:XX
} HC05_Device_t;

/* HC-05状态枚举 */
typedef enum {
    HC05_OK = 0,
    HC05_ERROR,
    HC05_TIMEOUT,
    HC05_NO_DEVICE,
    HC05_BUFFER_FULL,
    HC05_DUPLICATE_DEVICE
} HC05_StatusTypeDef;

/* 最大支持同时搜索的设备数量 */
#define MAX_DEVICES 5
/* 接收缓冲区大小 */
#define RX_BUFFER_SIZE 512

/* 函数声明 */
HC05_StatusTypeDef HC05_Init(void);
void HC05_SetKey(uint8_t state);
HC05_StatusTypeDef HC05_SendATCommand(char* cmd, char* response, uint32_t timeout);
HC05_StatusTypeDef HC05_SendATCommandWithKey(char* cmd, char* response, uint32_t timeout);
HC05_StatusTypeDef HC05_StartInquiry(HC05_Device_t* devices, uint8_t* device_count);
HC05_StatusTypeDef HC05_ClearAllPairedDevices(void);
HC05_StatusTypeDef HC05_GetModuleState(char* state);
void HC05_DeviceAddressToString(BluetoothDevice_t* device, char* str);
HC05_StatusTypeDef HC05_ScanDevices(HC05_Device_t* devices, uint8_t* device_count, uint8_t max_devices);

#endif /* __HC05_H */