#include "hc05.h"
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>   // 为 strtol 添加
static UART_HandleTypeDef *hc05_uart = NULL;

// ===================== 新增：扫描设备配置与存储 =====================
#define HC05_MAX_SCANNED_DEVICES 10  // 最大保存设备数，可根据需求调整
typedef struct {
    char mac_str[18];  // 标准MAC格式："XX:XX:XX:XX:XX:XX" + '\0'
} HC05_DeviceInfo;

// 静态存储扫描结果（自动去重）
static HC05_DeviceInfo hc05_scanned_devices[HC05_MAX_SCANNED_DEVICES];
static uint8_t hc05_scanned_device_count = 0;

// 辅助：检查MAC是否已存在（去重核心）
static bool HC05_IsMacDuplicate(const char *mac_str)
{
    for (uint8_t i = 0; i < hc05_scanned_device_count; i++)
    {
        if (strcmp(hc05_scanned_devices[i].mac_str, mac_str) == 0)
        {
            return true; // 重复设备
        }
    }
    return false; // 新设备
}
// ===================================================================

// 串口读取一行（以\n结尾，忽略\r）
static int UART_ReadLine(char *buffer, uint32_t maxLen, uint32_t timeoutMs)
{
    uint32_t start = HAL_GetTick();
    uint16_t idx = 0;
    memset(buffer, 0, maxLen);

    while ((HAL_GetTick() - start) < timeoutMs)
    {
        if (__HAL_UART_GET_FLAG(hc05_uart, UART_FLAG_RXNE))
        {
            uint8_t ch;
            HAL_UART_Receive(hc05_uart, &ch, 1, 10);
            if (ch == '\r') continue;
            if (ch == '\n')
            {
                buffer[idx] = '\0';
                return idx;
            }
            if (idx < maxLen - 1)
                buffer[idx++] = ch;
        }
    }
    return -1;
}

// HC05初始化，无KEY引脚操作
void HC05_Init(UART_HandleTypeDef *huart)
{
    hc05_uart = huart;
}

// 通用AT发送函数
bool HC05_SendAT(const char *cmd, char *response, uint16_t respSize, uint32_t timeoutMs)
{
    char fullCmd[64] = {0};
    snprintf(fullCmd, sizeof(fullCmd), "%s\r\n", cmd);
    HAL_UART_Transmit(hc05_uart, (uint8_t*)fullCmd, strlen(fullCmd), 100);

    uint32_t start = HAL_GetTick();
    char line[64] = {0};
    while ((HAL_GetTick() - start) < timeoutMs)
    {
        if (UART_ReadLine(line, sizeof(line), 200) > 0)
        {
            if (response != NULL && respSize > 0)
            {
                strncpy(response, line, respSize - 1);
                response[respSize - 1] = '\0';
            }
            if (strstr(line, "OK") != NULL)
            {
                return true;
            }
        }
    }
    return false;
//    char fullCmd[64];
//    snprintf(fullCmd, sizeof(fullCmd), "%s\r\n", cmd);
//    HAL_UART_Transmit(hc05_uart, (uint8_t*)fullCmd, strlen(fullCmd), 100);
//    uint32_t start = HAL_GetTick();
//    char line[64];
//    while ((HAL_GetTick() - start) < timeoutMs)
//    {
//        if (UART_ReadLine(line, sizeof(line), 200) > 0)
//        {
//            if (strstr(line, "OK") != NULL)
//                return true;
//            if (strstr(line, "ERROR") != NULL)
//                return false;
//        }
//    }
//    return false;
}

// 增强型AT命令：处理需要等待OK/ERROR的多行响应
static bool HC05_SendCommand(const char *cmd, char *respBuf, uint16_t bufSize, uint32_t timeoutMs)
{
    char fullCmd[64] = {0};
    snprintf(fullCmd, sizeof(fullCmd), "%s\r\n", cmd);
    HAL_UART_Transmit(hc05_uart, (uint8_t*)fullCmd, strlen(fullCmd), 100);
    uint32_t start = HAL_GetTick();
    char line[64] = {0};
    bool ok_received = false;
    if (respBuf) respBuf[0] = '\0';
    while ((HAL_GetTick() - start) < timeoutMs)
    {
        if (UART_ReadLine(line, sizeof(line), 200) > 0)
        {
            if (respBuf && strlen(respBuf) + strlen(line) + 1 < bufSize)
            {
                strcat(respBuf, line);
                strcat(respBuf, "\r\n");
            }
            if (strstr(line, "OK") != NULL)
                ok_received = true;
            else if (strstr(line, "ERROR") != NULL)
                return false;
        }
    }
    return ok_received;
}

// 基础AT通信测试
bool HC05_TestCommunication(void)
{
    return HC05_SendAT("AT", NULL, 0, 1000);
}

//// 修复：获取版本
bool HC05_GetVersion(char *version)
{
    // 发送命令（不等待响应）
    char fullCmd[] = "AT+VERSION?\r\n";
    HAL_UART_Transmit(hc05_uart, (uint8_t*)fullCmd, strlen(fullCmd), 100);

    uint32_t start = HAL_GetTick();
    char line[64] = {0};
    while ((HAL_GetTick() - start) < 1500)
    {
        if (UART_ReadLine(line, sizeof(line), 200) > 0)
        {
            // 查找版本信息行
            char *p = strstr(line, "+VERSION:");
            if (p != NULL)
            {
                strcpy(version, p + 9);  // 跳过 "+VERSION:"
                // 去除可能的空格或换行
                char *end = version + strlen(version) - 1;
                while (end > version && (*end == '\r' || *end == '\n' || *end == ' '))
                    *end-- = '\0';
                return true;
            }
            // 遇到 OK 表示结束（版本行应在 OK 之前）
            if (strstr(line, "OK") != NULL)
                break;
        }
    }
    return false;
}

// 修复：扫描周边蓝牙设备，兼容带冒号的MAC格式（原函数，保留）
bool HC05_ScanFirstDevice(char *addr)
{
    char resp[64] = {0};
    // 配置扫描模式：标准扫描、最多搜索10台、扫描时长5秒
//    HC05_SendAT("AT+INQM=1,5,5", resp, sizeof(resp), 800);
//    HAL_Delay(300);

    // 发起扫描查询
    HC05_SendAT("AT+INQ", NULL, 0, 500);

    uint32_t start = HAL_GetTick();
    char line[64] = {0};
    while ((HAL_GetTick() - start) < 8000)
    {
        if (UART_ReadLine(line, sizeof(line), 300) > 0)
        {
            // 匹配扫描结果行 +INQ:MAC,信号,类型
            if (strstr(line, "+INQ:") != NULL)
            {
                // 1. 先截取逗号前的原始MAC（带冒号，如 "20E4:6F:F47EF2"）
                char rawMacWithColon[32] = {0};
                sscanf(line, "+INQ:%[^,]", rawMacWithColon);

                // 2. 去掉中间的冒号，得到纯12位十六进制字符串
                char rawMac[13] = {0};
                int idx = 0;
                for (int i = 0; rawMacWithColon[i] != '\0' && idx < 12; i++)
                {
                    if (rawMacWithColon[i] != ':') // 跳过冒号
                    {
                        rawMac[idx++] = rawMacWithColon[i];
                    }
                }
                rawMac[12] = '\0'; // 确保字符串结束

                // 3. 格式化为标准MAC地址：XX:XX:XX:XX:XX:XX
                sprintf(addr, "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c",
                        rawMac[0], rawMac[1],
                        rawMac[2], rawMac[3],
                        rawMac[4], rawMac[5],
                        rawMac[6], rawMac[7],
                        rawMac[8], rawMac[9],
                        rawMac[10], rawMac[11]);

                HC05_CancelInquiry();
                return true;
            }
            // 收到OK代表扫描结束无设备
            if (strstr(line, "OK")) break;
        }
    }
    HC05_CancelInquiry();
    return false;
}

//bool HC05_ScanFirstDevice(char *addr)
//{
//    // 发送扫描命令
//    HC05_SendAT("AT+INQ", NULL, 0, 500);

//    uint32_t start = HAL_GetTick();
//    char line[64] = {0};
//    while ((HAL_GetTick() - start) < 8000)
//    {
//        if (UART_ReadLine(line, sizeof(line), 300) > 0)
//        {
//            // 寻找 +INQ: 开头
//            char *p = strstr(line, "+INQ:");
//            if (p != NULL)
//            {
//                p += 5; // 跳过 "+INQ:"
//                // 提取 MAC 字段（直到遇到逗号）
//                char mac_raw[32] = {0};
//                int i = 0;
//                while (*p && *p != ',' && i < 31)
//                    mac_raw[i++] = *p++;

//                // 解析 MAC 为 6 个数值段（支持任意分隔符：冒号或直接连续）
//                uint8_t mac_bytes[6];
//                int byte_idx = 0;
//                uint8_t val = 0;
//                int nibble_count = 0;

//                for (char *q = mac_raw; *q && byte_idx < 6; q++)
//                {
//                    char c = *q;
//                    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))
//                    {
//                        // 十六进制字符转数值
//                        uint8_t nibble;
//                        if (c >= '0' && c <= '9')      nibble = c - '0';
//                        else if (c >= 'A' && c <= 'F') nibble = c - 'A' + 10;
//                        else                           nibble = c - 'a' + 10;
//                        val = (val << 4) | nibble;
//                        nibble_count++;
//                        if (nibble_count == 2)
//                        {
//                            mac_bytes[byte_idx++] = val;
//                            val = 0;
//                            nibble_count = 0;
//                        }
//                    }
//                    else if (c == ':')
//                    {
//                        // 冒号可能出现在一个字节已完整时，或者作为分隔符
//                        if (nibble_count == 1)
//                        {
//                            // 单数位（如 "4:"），则当前值只有一个半字节，需补零？
//                            // 正确做法：保持当前值，等待下一个半字节？但冒号可能意味着结束。
//                            // 为安全，若只有一个半字节，则视为该字节只有低位，高位为0。
//                            mac_bytes[byte_idx++] = val;
//                            val = 0;
//                            nibble_count = 0;
//                        }
//                        // 如果已经有2个半字节，则已经存入，冒号只是分隔符，忽略
//                    }
//                }
//                // 循环结束后，如果还有半字节未存入（例如只有一位的情况）
//                if (nibble_count == 1)
//                {
//                    mac_bytes[byte_idx++] = val;  // 单字节，如 "4" 视为 0x04
//                }
//                else if (nibble_count == 2)
//                {
//                    // 已经在循环内存入，但可能因缺少冒号而未存入？实际上在2位时已存入，这里重复?
//                    // 为防止遗漏，若 byte_idx 还没满且 val 有效，则再存一次
//                    if (byte_idx < 6 && val != 0)
//                    {
//                        mac_bytes[byte_idx++] = val;
//                    }
//                }

//                // 验证是否成功解析出6个字节
//                if (byte_idx == 6)
//                {
//                    sprintf(addr, "%02X:%02X:%02X:%02X:%02X:%02X",
//                            mac_bytes[0], mac_bytes[1], mac_bytes[2],
//                            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
//                    HC05_CancelInquiry();
//                    return true;
//                }
//                // 解析失败，继续扫描下一行
//            }
//            if (strstr(line, "OK")) break;
//        }
//    }
////    HC05_CancelInquiry();
//    return false;
//}

// 取消扫描查询
void HC05_CancelInquiry(void)
{
    HC05_SendAT("AT+INQC", NULL, 0, 500);
}

// ===================== 新增：扫描所有设备并去重 =====================
/**
 * @brief 扫描周边所有蓝牙设备，自动去重并保存到内部列表
 * @return 扫描到的不重复设备数量
 */
uint8_t HC05_ScanAllDevicesWithDeduplication(void)
{
    // 初始化设备列表（每次扫描重置）
    hc05_scanned_device_count = 0;
    memset(hc05_scanned_devices, 0, sizeof(hc05_scanned_devices));

//    // 配置扫描模式（标准扫描、最多10台、扫描5秒）
//    HC05_SendAT("AT+INQM=1,10,5", NULL, 0, 800);
//    HAL_Delay(300);

    // 发起扫描查询
    HC05_SendAT("AT+INQ", NULL, 0, 500); // 500ms超时，不等待OK

    uint32_t start_time = HAL_GetTick();
    char line[64] = {0};
    const uint32_t scan_timeout = 8000; // 总超时=扫描时长+余量

    while ((HAL_GetTick() - start_time) < scan_timeout)
    {
        if (UART_ReadLine(line, sizeof(line), 300) > 0)
        {
            // 处理扫描结果行
            if (strstr(line, "+INQ:") != NULL)
            {
                // 1. 提取原始MAC（带冒号）
                char raw_mac_with_colon[32] = {0};
                if (sscanf(line, "+INQ:%[^,]", raw_mac_with_colon) != 1)
                    continue;

                // 2. 去掉冒号，得到12位纯十六进制MAC
                char raw_mac[13] = {0};
                int idx = 0;
                for (int i = 0; raw_mac_with_colon[i] != '\0' && idx < 12; i++)
                {
                    if (raw_mac_with_colon[i] != ':')
                        raw_mac[idx++] = raw_mac_with_colon[i];
                }
                raw_mac[12] = '\0';
                if (strlen(raw_mac) != 12)
                    continue; // MAC长度错误，跳过

                // 3. 格式化为标准MAC字符串
                char formatted_mac[18] = {0};
                sprintf(formatted_mac, "%c%c:%c%c:%c%c:%c%c:%c%c:%c%c",
                        raw_mac[0], raw_mac[1],
                        raw_mac[2], raw_mac[3],
                        raw_mac[4], raw_mac[5],
                        raw_mac[6], raw_mac[7],
                        raw_mac[8], raw_mac[9],
                        raw_mac[10], raw_mac[11]);

                // 4. 去重检查，新设备则加入列表
                if (!HC05_IsMacDuplicate(formatted_mac) && 
                    hc05_scanned_device_count < HC05_MAX_SCANNED_DEVICES)
                {
                    strcpy(hc05_scanned_devices[hc05_scanned_device_count].mac_str, formatted_mac);
                    hc05_scanned_device_count++;
                }
            }
            // 收到OK表示扫描结束，退出循环
            else if (strstr(line, "OK") != NULL)
            {
                break;
            }
        }
    }

    HC05_CancelInquiry();
    return hc05_scanned_device_count;
}

/**
 * @brief 获取扫描到的设备总数
 * @return 不重复设备数量
 */
uint8_t HC05_GetScannedDeviceCount(void)
{
    return hc05_scanned_device_count;
}

/**
 * @brief 获取指定索引的设备MAC地址
 * @param index 设备索引（0 ~ 设备总数-1）
 * @param mac_buf 存储MAC的缓冲区（需≥18字节）
 * @return true=获取成功，false=索引无效/缓冲区为空
 */
bool HC05_GetScannedDeviceMac(uint8_t index, char *mac_buf)
{
    if (index >= hc05_scanned_device_count || mac_buf == NULL)
        return false;

    strcpy(mac_buf, hc05_scanned_devices[index].mac_str);
    return true;
}
// ===================================================================
