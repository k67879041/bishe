#include "funexit.h"
#include "stm32f4xx_hal.h"
#include "stdio.h"

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  // 软件消抖（10ms）
  HAL_Delay(10);

  if (GPIO_Pin == GPIO_PIN_12 && HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_12) == GPIO_PIN_RESET)
  {
    printf("PA12下降沿中断触发！\r\n");
  }
  else if (GPIO_Pin == GPIO_PIN_15 && HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_15) == GPIO_PIN_RESET)
  {
    printf("PA15下降沿中断触发！\r\n");
  }

  // 清除中断标志位
  __HAL_GPIO_EXTI_CLEAR_IT(GPIO_Pin);
}
