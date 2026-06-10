#include "hc05.h"
#include <string.h>
#include <stdio.h>

static UART_HandleTypeDef *hc05_uart = NULL;

// 串口读取一行（以\n结尾，最多maxLen-1个字符）
static int UART_ReadLine(char *buffer, uint32_t maxLen, uint32_t timeoutMs) {
    uint32_t start = HAL_GetTick();
    uint16_t idx = 0;
    while ((HAL_GetTick() - start) < timeoutMs) {
        if (__HAL_UART_GET_FLAG(hc05_uart, UART_FLAG_RXNE)) {
            uint8_t ch;
            HAL_UART_Receive(hc05_uart, &ch, 1, 10);
            if (ch == '\r') continue;           // 忽略回车
            if (ch == '\n') {
                buffer[idx] = '\0';
                return idx;                     // 返回实际读取字节数
            }
            if (idx < maxLen - 1)
                buffer[idx++] = ch;
        }
    }
    return -1;  // 超时
}

// 初始化：保存串口句柄，可在这里拉高KEY引脚（若需要）
void HC05_Init(UART_HandleTypeDef *huart) {
    hc05_uart = huart;
    // 如果HC-05需要KEY引脚拉高进入AT模式，请在此添加GPIO操作
    // 例如：HAL_GPIO_WritePin(KEY_GPIO_Port, KEY_Pin, GPIO_PIN_SET);
    // HAL_Delay(200);
}

// 核心AT命令发送函数
bool HC05_SendAT(const char *cmd, char *response, uint16_t respSize, uint32_t timeoutMs) {
    // 发送命令 + "\r\n"
    char fullCmd[64];
    snprintf(fullCmd, sizeof(fullCmd), "%s\r\n", cmd);
    HAL_UART_Transmit(hc05_uart, (uint8_t*)fullCmd, strlen(fullCmd), 100);

    // 循环读取，直到找到 "OK" 或超时
    uint32_t start = HAL_GetTick();
    char line[64];
    while ((HAL_GetTick() - start) < timeoutMs) {
        if (UART_ReadLine(line, sizeof(line), 200) > 0) {
            if (strstr(line, "OK") != NULL) {
                // 将完整响应复制到输出缓冲区（可选）
                if (response && respSize > 0) {
                    strncpy(response, line, respSize - 1);
                    response[respSize - 1] = '\0';
                }
                return true;
            }
        }
    }
    return false;
}

// 获取版本信息（AT+VER?）
bool HC05_GetVersion(char *version) {
    char resp[64];
    if (HC05_SendAT("AT+VERSION？", resp, sizeof(resp), 1500)) {
        // 响应格式类似 "+VER=2.0-20100601"
        char *p = strstr(resp, "+VERSION=");
        if (p) {
            strcpy(version, p + 5);
            return true;
        }
    }
    return false;
}

// 扫描第一个设备并返回其MAC地址
bool HC05_ScanFirstDevice(char *addr) {
    // 确保模块处于主模式（用户已设置为主机模式，可跳过）
    // 设置查询模式：标准查询，最多10个设备，超时5秒
    HC05_SendAT("AT+INQM=0,10,5", NULL, 0, 500);
    
    // 开始查询
    HC05_SendAT("AT+INQ", NULL, 0, 500);
    
    // 读取查询结果，直到找到第一个+INQ行或超时
    uint32_t start = HAL_GetTick();
    char line[64];
    while ((HAL_GetTick() - start) < 8000) {   // 等待扫描结果，最长8秒
        if (UART_ReadLine(line, sizeof(line), 200) > 0) {
            // 示例响应：+INQ:000B34:2A3F4E,1F,FF
            if (strstr(line, "+INQ:") != NULL) {
                // 解析MAC地址（格式：XXYYZZ:XXYYZZ）
                char macRaw[13] = {0};
                if (sscanf(line, "+INQ:%4s%4s%4s", &macRaw[0], &macRaw[4], &macRaw[8]) == 3) {
                    sprintf(addr, "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c",
                        macRaw[0], macRaw[1], macRaw[2], macRaw[3],
                        macRaw[4], macRaw[5], macRaw[6], macRaw[7],
                        macRaw[8], macRaw[9], macRaw[10], macRaw[11]);
                    // 成功获取后退出扫描
                    HC05_CancelInquiry();
                    return true;
                }
            }
            // 如果收到"OK"，表示查询结束但未找到设备
            if (strstr(line, "OK") != NULL) {
                break;
            }
        }
    }
    // 未找到设备，取消扫描
    HC05_CancelInquiry();
    return false;
}

// 取消正在进行的查询
void HC05_CancelInquiry(void) {
    HC05_SendAT("AT+INQC", NULL, 0, 500);
}