/**
 ******************************************************************************
 * @file           : bsp_syn6288.h
 * @brief          : SYN6288语音合成模块驱动头文件
 * @author         :
 * @date           :
 * @version        : V1.2
 * @description    : 基于STM32 HAL库 | 串口2 9600 8N1 | GB2312中文编码 | PA0为BUSY状态引脚
 *                  模块功能：文本转语音播报、停止/暂停/恢复播放、BUSY状态检测
 ******************************************************************************
 */

#ifndef __BSP_SYN6288_H
#define __BSP_SYN6288_H

/* 包含必要的HAL库头文件 */
#include "main.h"
#include "stm32f1xx_hal.h"
#include "usart.h"   // 关键：包含串口2句柄huart2定义，解决未定义报错
#include <string.h>
#include <stdarg.h>  // 新增：可变参数头文件（支持格式化函数）

/* ========================= 驱动配置区（可根据硬件修改） ========================= */
#define SYN6288_UART_HANDLE    huart2      // 指定语音模块使用的串口句柄（串口2）
#define SYN6288_FRAME_HEAD     0xFD        // SYN6288通信协议固定帧头
#define SYN6288_MAX_TEXT_LEN   200         // 单次播报最大文本长度（模块限制）

/* ========================= 文本编码格式定义 ========================= */
#define SYN6288_ENC_GB2312     0           // GB2312中文编码（本驱动默认使用）

/* ========================= 模块命令字定义（手册标准） ========================= */
#define SYN6288_CMD_PLAY       0x01        // 合成语音并播放命令
#define SYN6288_CMD_STOP       0x02        // 停止播放命令
#define SYN6288_CMD_PAUSE      0x03        // 暂停播放命令
#define SYN6288_CMD_RESUME     0x04        // 恢复播放命令
#define SYN6288_CMD_QUERY      0x21        // 查询模块状态命令
#define SYN6288_CMD_SLEEP      0x88        // 模块休眠命令

/* ========================= BUSY状态引脚配置（PA0） ========================= */
// PA0：高电平=模块忙（正在播报），低电平=模块空闲
#define SYN6288_BUSY_GPIO_PORT  GPIOA      // BUSY引脚端口
#define SYN6288_BUSY_GPIO_PIN   GPIO_PIN_0 // BUSY引脚编号

/* ========================= 外部函数声明 ========================= */
void BSP_SYN6288_Init(void);
HAL_StatusTypeDef BSP_SYN6288_SendText(const uint8_t *text, uint16_t len);
HAL_StatusTypeDef BSP_SYN6288_Stop(void);
HAL_StatusTypeDef BSP_SYN6288_Pause(void);
HAL_StatusTypeDef BSP_SYN6288_Resume(void);
uint8_t BSP_SYN6288_GetBusy(void);

// ===================== 新增：格式化播报函数（支持变量） =====================
HAL_StatusTypeDef BSP_SYN6288_PlayFormatted(const char *format, ...);

#endif /* __BSP_SYN6288_H */