/**
 ******************************************************************************
 * @file           : bsp_syn6288.c
 * @brief          : SYN6288语音合成模块驱动实现文件
 * @author         :
 * @date           :
 * @description    : 实现协议帧封装、异或校验、串口发送、状态读取
 ******************************************************************************
 */
#include "bsp_syn6288.h"

/**
 * @brief  SYN6288协议异或校验函数
 * @param  start: 校验数据起始地址
 * @param  end: 校验数据结束地址
 * @retval uint8_t: 校验结果
 * @note   模块通信必须校验，保证数据传输正确性
 */
static uint8_t SYN6288_XOR_Check(const uint8_t *start, const uint8_t *end)
{
    uint8_t xor = 0;
    // 遍历数据，逐字节异或计算校验值
    while (start <= end)
    {
        xor ^= *start++;
    }
    return xor;
}

/**
 * @brief  SYN6288模块初始化
 * @note   硬件PA0引脚已在CubeMX提前配置为输入，本函数无需重复初始化
 * @retval 无
 */
void BSP_SYN6288_Init(void)
{
    // 空实现：PA0已配置，避免重复初始化导致硬件冲突
}

/**
 * @brief  发送GB2312文本，驱动模块播报语音
 * @param  text: 待播报的文本指针
 * @param  len: 文本字节长度
 * @retval HAL_StatusTypeDef: 串口发送结果
 * @note   发送前自动等待模块空闲，防止数据丢失
 */
HAL_StatusTypeDef BSP_SYN6288_SendText(const uint8_t *text, uint16_t len)
{
    // 参数合法性判断：长度超限/空指针直接返回错误
    if(len > SYN6288_MAX_TEXT_LEN || text == NULL)
        return HAL_ERROR;

    // 等待模块空闲（BUSY为低电平），再发送数据
    while(BSP_SYN6288_GetBusy())
    {
        HAL_Delay(1);
    }

    // 计算数据区长度：命令(1)+参数(1)+文本(len)+校验(1)
    uint16_t data_len = len + 3;
    // 定义协议帧缓冲区（最大长度+帧头+长度+校验）
    uint8_t frame[SYN6288_MAX_TEXT_LEN + 6] = {0};
    uint16_t idx = 0;

    // ========= 组装SYN6288通信协议帧 =========
    frame[idx++] = SYN6288_FRAME_HEAD;              // 1. 写入帧头
    frame[idx++] = (data_len >> 8) & 0xFF;          // 2. 写入数据长度高8位
    frame[idx++] = data_len & 0xFF;                 // 3. 写入数据长度低8位
    frame[idx++] = SYN6288_CMD_PLAY;                // 4. 写入播放命令
    frame[idx++] = 0x00;                            // 5. 写入参数：无背景音乐+GB2312编码

    // 6. 写入待播报的文本数据
    for(uint16_t i=0; i<len; i++)
        frame[idx++] = text[i];

    // 7. 计算并写入异或校验值
    uint8_t xor = SYN6288_XOR_Check(frame, frame + idx -1);
    frame[idx++] = xor;

    // 串口2发送协议帧，超时100ms
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&SYN6288_UART_HANDLE, frame, idx, 100);
    HAL_Delay(10);  // 协议要求：帧间隔至少8ms
    return ret;
}

/**
 * @brief  停止语音播报
 * @retval HAL_StatusTypeDef: 发送状态
 */
HAL_StatusTypeDef BSP_SYN6288_Stop(void)
{
    // 定义停止命令固定帧
    uint8_t frame[] = {0xFD,0x00,0x02,0x02,0xFF};
    // 计算校验值
    frame[4] = SYN6288_XOR_Check(frame, frame+3);
    // 串口发送
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&SYN6288_UART_HANDLE, frame, 5, 100);
    HAL_Delay(10);
    return ret;
}

/**
 * @brief  暂停语音播报
 * @retval HAL_StatusTypeDef: 发送状态
 */
HAL_StatusTypeDef BSP_SYN6288_Pause(void)
{
    // 定义暂停命令固定帧
    uint8_t frame[] = {0xFD,0x00,0x02,0x03,0xFF};
    frame[4] = SYN6288_XOR_Check(frame, frame+3);
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&SYN6288_UART_HANDLE, frame, 5, 100);
    HAL_Delay(10);
    return ret;
}

/**
 * @brief  恢复语音播报
 * @retval HAL_StatusTypeDef: 发送状态
 */
HAL_StatusTypeDef BSP_SYN6288_Resume(void)
{
    // 定义恢复命令固定帧
    uint8_t frame[] = {0xFD,0x00,0x02,0x04,0xFF};
    frame[4] = SYN6288_XOR_Check(frame, frame+3);
    HAL_StatusTypeDef ret = HAL_UART_Transmit(&SYN6288_UART_HANDLE, frame, 5, 100);
    HAL_Delay(10);
    return ret;
}

/**
 * @brief  读取BUSY引脚状态，判断模块是否正在播报
 * @retval uint8_t: 1=忙，0=空闲
 */
uint8_t BSP_SYN6288_GetBusy(void)
{
    // 读取PA0电平
    return HAL_GPIO_ReadPin(SYN6288_BUSY_GPIO_PORT, SYN6288_BUSY_GPIO_PIN);
}

// ===================== 新增：格式化播报函数（支持变量） =====================
/**
 * @brief  格式化播报（支持中文+数字变量）
 * @param  format: 格式化文本，例如 "应到10人，实到%d人"
 * @param  ...: 可变参数（整型数字变量）
 * @retval HAL_StatusTypeDef: 发送结果
 * @note   自动拼接中文+变量，调用底层SendText实现播报
 */
HAL_StatusTypeDef BSP_SYN6288_PlayFormatted(const char *format, ...)
{
    uint8_t buffer[SYN6288_MAX_TEXT_LEN] = {0}; // 格式化缓冲区
    va_list args;                               // 可变参数列表

    // 初始化可变参数
    va_start(args, format);
    // 格式化字符串（中文+数字变量拼接）
    vsnprintf((char *)buffer, sizeof(buffer), format, args);
    // 结束可变参数
    va_end(args);

    // 调用原有播报函数，发送拼接好的文本
    return BSP_SYN6288_SendText(buffer, strlen((char *)buffer));
}
