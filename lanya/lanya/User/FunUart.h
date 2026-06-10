#ifndef __FUNUART_H
#define __FUNUART_H

#include "stm32f1xx_hal.h"

#define RX_BUFFER_SIZE 4096

extern uint8_t u8RxBuffer[] ;


void vFunUartReceiveInit(void)  ;
void vFunUartSendByte(uint8_t byte) ;
void vFunUartSendString(char* str) ;



#endif
