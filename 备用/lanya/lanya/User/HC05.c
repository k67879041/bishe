#include "hc05.h"

/* 外部变量声明 */
extern UART_HandleTypeDef huart1;

/* 内部全局缓冲区 */
static uint8_t uart_rx_buffer[RX_BUFFER_SIZE];
static uint16_t rx_write_ptr = 0;
static uint16_t rx_read_ptr = 0;

/**
 * @brief  清空接收缓冲区
 */
static void HC05_ClearRxBuffer(void)
{
    rx_write_ptr = 0;
    rx_read_ptr = 0;
    memset(uart_rx_buffer, 0, RX_BUFFER_SIZE);
}

/**
 * @brief  从接收缓冲区读取一个字节
 * @param  byte: 输出字节
 * @retval 0=成功，1=缓冲区空
 */
static uint8_t HC05_ReadByte(uint8_t* byte)
{
    if(rx_read_ptr == rx_write_ptr)
    {
        return 1;
    }
    
    *byte = uart_rx_buffer[rx_read_ptr++];
    if(rx_read_ptr >= RX_BUFFER_SIZE)
    {
        rx_read_ptr = 0;
    }
    
    return 0;
}

/**
 * @brief  从接收缓冲区读取一行（以\r\n结尾）
 * @param  line: 输出行缓冲区
 * @param  max_len: 最大长度
 * @retval 0=成功，1=无完整行
 */
static uint8_t HC05_ReadLine(char* line, uint16_t max_len)
{
    uint8_t byte;
    uint16_t len = 0;
    
    while(HC05_ReadByte(&byte) == 0 && len < max_len - 1)
    {
        line[len++] = byte;
        
        /* 检查是否到达行尾 */
        if(len >= 2 && line[len-2] == '\r' && line[len-1] == '\n')
        {
            line[len] = '\0';
            return 0;
        }
    }
    
    return 1;
}

/**
 * @brief  接收所有可用数据到缓冲区
 * @param  timeout: 超时时间(ms)，0=只接收当前可用数据
 */
static void HC05_ReceiveAll(uint32_t timeout)
{
    uint32_t start_time = HAL_GetTick();
    uint8_t byte;
    
    do
    {
        if(HAL_UART_Receive(&HC05_UART_HANDLE, &byte, 1, 10) == HAL_OK)
        {
            uart_rx_buffer[rx_write_ptr++] = byte;
            if(rx_write_ptr >= RX_BUFFER_SIZE)
            {
                rx_write_ptr = 0;
            }
        }
    } while(HAL_GetTick() - start_time < timeout);
}

/**
 * @brief  检查设备是否已存在于列表中（去重）
 * @param  devices: 设备列表
 * @param  count: 设备数量
 * @param  mac: 待检查的MAC地址
 * @retval 1=已存在，0=不存在
 */
static uint8_t HC05_IsDeviceDuplicate(HC05_Device_t* devices, uint8_t count, uint8_t* mac)
{
    for(uint8_t i = 0; i < count; i++)
    {
        if(memcmp(devices[i].base.mac, mac, 6) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief  HC-05模块初始化
 * @note   先发送AT测试指令，确认返回OK后再进行后续操作
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_Init(void)
{
    char response[32];
    
    /* 清空缓冲区 */
    HC05_ClearRxBuffer();
	
    HC05_SetKey(1);
    HAL_Delay(10);
		HC05_SetKey(0);
    /* 第一步：发送AT测试指令，确认模块正常 */
    if(HC05_SendATCommand("AT\r\n", response, 100) != HC05_OK)
    {
        return HC05_ERROR;
    }
    
    if(strstr(response, "OK") == NULL)
    {
        return HC05_ERROR;
    }
    
    return HC05_OK;
}

/**
 * @brief  设置KEY引脚电平
 * @param  state: 1=高电平, 0=低电平
 */
void HC05_SetKey(uint8_t state)
{
    HAL_GPIO_WritePin(HC05_KEY_GPIO_PORT, HC05_KEY_GPIO_PIN, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief  发送普通AT指令
 * @param  cmd: AT指令字符串
 * @param  response: 响应缓冲区
 * @param  timeout: 超时时间(ms)
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_SendATCommand(char* cmd, char* response, uint32_t timeout)
{
    uint32_t start_time = HAL_GetTick();
    char line[128];
    
    /* 清空缓冲区 */
    HC05_ClearRxBuffer();
    
    /* 发送指令 */
    HAL_UART_Transmit(&HC05_UART_HANDLE, (uint8_t*)cmd, strlen(cmd), timeout);
    
    /* 接收响应 */
    while(HAL_GetTick() - start_time < timeout)
    {
        HC05_ReceiveAll(10);
        
        if(HC05_ReadLine(line, sizeof(line)) == 0)
        {
            /* 检查是否收到OK或ERROR */
            if(strstr(line, "OK\r\n") != NULL || strstr(line, "ERROR:") != NULL)
            {
                strcpy(response, line);
                
                if(strstr(response, "ERROR:") != NULL)
                {
                    return HC05_ERROR;
                }
                
                return HC05_OK;
            }
        }
    }
    
    return HC05_TIMEOUT;
}

/**
 * @brief  发送需要持续拉高KEY的AT指令（如AT+INQ）
 * @param  cmd: AT指令字符串
 * @param  response: 响应缓冲区
 * @param  timeout: 超时时间(ms)
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_SendATCommandWithKey(char* cmd, char* response, uint32_t timeout)
{
    uint32_t start_time = HAL_GetTick();
    char line[128];
    
    /* 清空缓冲区 */
    HC05_ClearRxBuffer();
    
    /* 发送指令前拉高KEY */
    HC05_SetKey(1);
    HAL_Delay(10);
    
    /* 发送指令 */
    HAL_UART_Transmit(&HC05_UART_HANDLE, (uint8_t*)cmd, strlen(cmd), timeout);
    
    /* 接收响应，直到超时或收到OK */
    while(HAL_GetTick() - start_time < timeout)
    {
        HC05_ReceiveAll(10);
        
        if(HC05_ReadLine(line, sizeof(line)) == 0)
        {
            /* 检查是否收到OK */
            if(strstr(line, "OK\r\n") != NULL)
            {
                strcpy(response, line);
                HC05_SetKey(0);
                return HC05_OK;
            }
            /* 检查是否收到ERROR */
            else if(strstr(line, "ERROR:") != NULL)
            {
                strcpy(response, line);
                HC05_SetKey(0);
                return HC05_ERROR;
            }
        }
    }
    
    /* 超时后拉低KEY */
    HC05_SetKey(0);
    return HC05_TIMEOUT;
}

/**
 * @brief  启动蓝牙设备查询并自动去重
 * @note   整个查询期间保持KEY为高电平，自动处理多个INQ结果和重复设备
 * @param  devices: 输出设备信息数组
 * @param  device_count: 输出找到的设备数量
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_StartInquiry(HC05_Device_t* devices, uint8_t* device_count)
{
    uint32_t start_time;
    char line[128];
    uint8_t count = 0;
    
    *device_count = 0;
    
    /* 初始化设备数组 */
    for(uint8_t i = 0; i < MAX_DEVICES; i++)
    {
        devices[i].base.is_valid = 0;
        memset(devices[i].base.mac, 0, 6);
    }
    
    /* 清空缓冲区 */
    HC05_ClearRxBuffer();
    
    /* 拉高KEY，准备发送INQ指令 */
    HC05_SetKey(1);
    HAL_Delay(10);
    
    /* 发送INQ指令 */
    HAL_UART_Transmit(&HC05_UART_HANDLE, (uint8_t*)"AT+INQ\r\n", 8, 1000);
    
    /* 持续接收数据，直到超时（7秒，匹配您的INQM=1,5,5配置） */
    start_time = HAL_GetTick();
    while(HAL_GetTick() - start_time < 7000 && count < MAX_DEVICES)
    {
        HC05_ReceiveAll(10);
        
        /* 处理所有收到的行 */
        while(HC05_ReadLine(line, sizeof(line)) == 0)
        {
            /* 解析INQ结果 */
            if(strstr(line, "+INQ:") != NULL)
            {
                char* ptr = line + 5;
                uint32_t nap, uap, lap;
                uint32_t device_class;
                uint32_t rssi_hex;
                uint8_t mac[6];
                
                /* 解析蓝牙地址: NAP:UAP:LAP */
                if(sscanf(ptr, "%x:%x:%x,%x,%x", &nap, &uap, &lap, &device_class, &rssi_hex) == 5)
                {
                    /* 转换为标准6字节MAC地址 */
                    mac[0] = (nap >> 8) & 0xFF;
                    mac[1] = nap & 0xFF;
                    mac[2] = uap & 0xFF;
                    mac[3] = (lap >> 16) & 0xFF;
                    mac[4] = (lap >> 8) & 0xFF;
                    mac[5] = lap & 0xFF;
                    
                    /* 检查是否重复 */
                    if(HC05_IsDeviceDuplicate(devices, count, mac) == 0)
                    {
                        /* 保存设备信息 */
                        memcpy(devices[count].base.mac, mac, 6);
                        devices[count].base.device_class = device_class;
                        devices[count].base.rssi = (int8_t)rssi_hex;
                        devices[count].base.is_valid = 1;
                        
                        /* 格式化地址字符串 */
                        HC05_DeviceAddressToString(&devices[count].base, devices[count].address);
                        
                        count++;
                    }
                }
            }
            /* 收到OK表示查询结束 */
            else if(strstr(line, "OK\r\n") != NULL)
            {
                goto inquiry_end;
            }
            /* 收到ERROR表示查询失败 */
            else if(strstr(line, "ERROR:") != NULL)
            {
                HC05_SetKey(0);
                return HC05_ERROR;
            }
        }
    }
    
inquiry_end:
    /* 查询结束，拉低KEY */
    HC05_SetKey(0);
    
    *device_count = count;
    
    if(count == 0)
    {
        return HC05_NO_DEVICE;
    }
    
    return HC05_OK;
}

/**
 * @brief  一站式扫描设备函数
 * @param  devices: 输出设备信息数组
 * @param  device_count: 输出找到的设备数量
 * @param  max_devices: 最大允许返回的设备数（保留参数，兼容旧接口）
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_ScanDevices(HC05_Device_t* devices, uint8_t* device_count, uint8_t max_devices)
{
    /* 先发送AT测试指令，确认模块正常 */
    char response[32];
    if(HC05_SendATCommand("AT\r\n", response, 1000) != HC05_OK)
    {
        return HC05_ERROR;
    }
    
    if(strstr(response, "OK") == NULL)
    {
        return HC05_ERROR;
    }
    
    /* 启动查询并自动去重 */
    return HC05_StartInquiry(devices, device_count);
}

/**
 * @brief  清除所有已配对设备
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_ClearAllPairedDevices(void)
{
    char response[32];
    return HC05_SendATCommandWithKey("AT+RMAAD\r\n", response, 1000);
}

/**
 * @brief  获取模块当前工作状态
 * @retval HC05状态
 */
HC05_StatusTypeDef HC05_GetModuleState(char* state)
{
    char response[64];
    
    HC05_StatusTypeDef status = HC05_SendATCommand("AT+STATE?\r\n", response, 1000);
    
    if(status == HC05_OK)
    {
        /* 提取状态信息 */
        char* start = strstr(response, "+STATE:");
        if(start != NULL)
        {
            start += 7;
            char* end = strstr(start, "\r\n");
            if(end != NULL)
            {
                *end = '\0';
                strcpy(state, start);
            }
        }
    }
    
    return status;
}

/**
 * @brief  将蓝牙设备地址转换为标准MAC格式: XX:XX:XX:XX:XX:XX
 * @param  device: 设备信息结构体
 * @param  str: 输出字符串缓冲区 (至少18字节)
 */
void HC05_DeviceAddressToString(BluetoothDevice_t* device, char* str)
{
    sprintf(str, "%02X:%02X:%02X:%02X:%02X:%02X",
            device->mac[0],
            device->mac[1],
            device->mac[2],
            device->mac[3],
            device->mac[4],
            device->mac[5]);
}