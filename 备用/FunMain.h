
#ifndef __FUNMAIN_H
#define __FUNMAIN_H

#include "main.h"
#include "stdio.h"
#include "string.h "
#include "gpio.h"
#include "usart.h"
#include "i2c.h"
#include "bsp_oled.h"
#include "funuart.h"
#include "hc05.h"
#include "bsp_syn6288.h"
#include "bsp_w25q64.h"
#include "funsofttimer.h"
#include "msg.h"
#include "stm32f1xx_hal.h"
#include "bsp_oled.h"
#include "hc05.h"
//#include <string.h>
//#include <stdio.h>
#include <stdbool.h>
#include "bt_db.h"
void vFunInit(void);
void vFunLoop(void);

#endif
