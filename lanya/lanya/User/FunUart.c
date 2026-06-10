#include "funuart.h"
#include "usart.h"
#include "stdio.h"
#include "string.h "




extern	uint32_t data_stat  ;

//1：接收指定数量的字节 或者 指定字符结束的一行数据， 每收到指定数量的字符，进入中断。
 //0：接收缓冲区IDLE，进入中断，用于接收不定数量，3bit时间间隔的数据帧


#define IS_USART_RECEIVE_LINE 0   
#define USART_RECEIVE_LINE_LEN 4096  //串口接收中断。收到USART_RECEIVE_LINE_LEN字节数后，触发回调函数HAL_UART_RxCpltCallback。



uint8_t u8RxBuffer[RX_BUFFER_SIZE];
uint8_t u8RxData;

// 串口接收初始化函数 可以空闲中断，也可以接收到1字节中断，分表调用不同的回调函数。
void vFunUartReceiveInit(void)
{

#if IS_USART_RECEIVE_LINE	 
 	HAL_UART_Receive_IT(&huart3, & u8RxData, 1);//串口接收中断。收到USART_RECEIVE_LINE_LEN字节数触发中断。
	
	#else
	
  HAL_UARTEx_ReceiveToIdle_IT(&huart3,  u8RxBuffer, RX_BUFFER_SIZE); // 串口空闲中断
#endif	
}



 

/*
该函数实现了一个基于中断的串口数据接收机制，采用"行接收"方式（以换行符为结束标志），
通过循环缓冲区实现连续数据的接收和处理。每次接收一个字符后，会重新使能接收中断，
形成一个接收中断的闭环，确保串口通信的连续性。

*/
// 串口接收完成中断回调函数
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
 
  if (huart->Instance == USART1) // 判断是否为USART1中断
  {
		
     //指定数量的字符中断     
	
		u8RxBuffer[data_stat % RX_BUFFER_SIZE] = u8RxData;
		data_stat ++ ;
		
  //	vPutMsg(MSG_UART_RECIEVE_LINE, 0 );
			// 重新启动接收中断
			HAL_UART_Receive_IT(&huart3,  u8RxBuffer, 1);
	}
}

 

// 串口空闲中断回调函数
/*
该函数用于处理 UART 空闲中断， 
它主要负责在接收到完整数据帧后，对数据进行处理（如解析、存储等），
并重新启动接收中断以继续接收下一个数据帧。
*/
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if (huart->Instance == USART1)
  {
    // 确认串口实例
    // 处理接收到的不定长数据（Size为实际接收字节数）

    // 示例：打印接收数据   可以将这个数组送给一个处理函数
  //  printf("Received %d bytes: %s\n", Size, u8RxBuffer);
    // 重启IDLE中断接收（关键步骤，否则仅接收一次）
	
    HAL_UARTEx_ReceiveToIdle_IT(&huart3, u8RxBuffer, RX_BUFFER_SIZE);
  }
} 



void vFunUartSendByte(uint8_t byte)
{
  HAL_UART_Transmit_IT(&huart3, &byte, 1);
}

void vFunUartSendString(char *str)
{
  HAL_UART_Transmit_IT(&huart3, (uint8_t *)str, strlen(str));
}

// printf 通过miclib调用
int fputc(int ch, FILE *f)
{
  HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, 0xFFFF);
  return ch;
}
