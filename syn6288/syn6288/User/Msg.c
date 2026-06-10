
#include "msg.h"
#include "stm32f407xx.h"

// 局部的消息队列，仅供本函数使用。
static MSG_FIFO_T myMsg;

/*
*********************************************************************************************************
*	函 数 名: vMsgInit
*	功能说明: 清空消息FIFO缓冲区
*	形    参：无
*	返 回 值: 无
*********************************************************************************************************
*/
void vMsgInit(void)
{
  myMsg.u8Read = 0;
  myMsg.u8Write = 0;
  myMsg.u8MsgCount = 0;
}

/*
*********************************************************************************************************
*	函 数 名: PutMsg
*	功能说明: 将1个消息压入消息FIFO缓冲区。
*	形    参:  _MsgType : 消息代码
*			  _pMsgData : 消息参数，一般指向某个特定的结构体.
*或者是0 返 回 值: 无
*********************************************************************************************************
*/
void vPutMsg(MSGTypeDef _MsgType, uint32_t _u32MsgData)

{
  if (myMsg.u8MsgCount >= MSG_FIFO_SIZE)
    return;

  myMsg.Buf[myMsg.u8Write].MsgType = _MsgType;
  myMsg.Buf[myMsg.u8Write].MsgData = _u32MsgData;

  // volitite 易变的，会被很多函数，甚至中断改变的变量，
  // 在使用之前，必须先关闭中断。
  __disable_irq(); /* 关中断 EA = 0 */
  myMsg.u8MsgCount++;
  __enable_irq(); /* 开中断  EA = 1 */

  // 环形队列
  myMsg.u8Write++;
  myMsg.u8Write %= MSG_FIFO_SIZE;
}

/*
*********************************************************************************************************
*	函 数 名: vGetMsg
*	功能说明: 从消息FIFO缓冲区读取一个键值。
*	形    参:  无
*	返 回 值:
*********************************************************************************************************
*/
void vGetMsg(MSG_T *_pMsg)

{

  if (myMsg.u8MsgCount == 0)
  {
    _pMsg->MsgType = MSG_NONE;
  }
  else
  {
    _pMsg->MsgType = myMsg.Buf[myMsg.u8Read].MsgType;
    _pMsg->MsgData = myMsg.Buf[myMsg.u8Read].MsgData;

    __disable_irq(); /* 关中断 */
    myMsg.u8MsgCount--;
    __enable_irq(); /* 开中断 */

    myMsg.u8Read++;
    myMsg.u8Read %= MSG_FIFO_SIZE;
  }
}
