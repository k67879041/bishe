
#include "stm32f407xx.h"

#ifndef __MSG_H
#define __MSG_H

#define MSG_FIFO_SIZE 10 /* 消息缓存个数 */

// 消息类型
typedef enum
{

  MSG_NONE = 0, // 无消息

  MSG_KEYPRESS,           // 键按下
  MSG_KEY_SHORT_RELEASE,  // 键短按释放
  MSG_KEY_LONG_HOLD,      // 键长按保持
  MSG_KEY_LONG_RELEASE,   // 键长按释放
  MSG_UART_RECIEVE_FRAME, // 收到一帧串口数据
  MSG_UART_RECIEVE_LINE,  // 收到一行字符串，回车符结束
  MSG_UPDATA_TEMP,        // 更新温度数据
} MSGTypeDef;

/* 按键FIFO用到变量 */
typedef struct
{
  MSGTypeDef MsgType;   /* 消息类型 */
  uint32_t MsgData; /* 消息数据 */
} MSG_T;

/* 按键FIFO用到变量 */
typedef struct
{
  MSG_T Buf[MSG_FIFO_SIZE]; /* 消息缓冲区 */
  uint8_t u8Read;       /* 缓冲区读指针1 */
  uint8_t u8Write;      /* 缓冲区写指针 */
  uint8_t u8MsgCount; /*  消息数量  */
} MSG_FIFO_T;

/* 供外部调用的函数声明 */
void vMsgInit(void);
void vPutMsg(MSGTypeDef _MsgType, uint32_t _MsgData);
void vGetMsg(MSG_T *_pMsg);

#endif

/***************************** 安富莱电子 www.armfly.com (END OF FILE)
 * *********************************/
