#include "stm32f1xx_hal.h" // Device header
#include "bsp_oled.h"
#include "stdlib.h"
#include "init.h"

extern I2C_HandleTypeDef hi2c1;

// 初始化都放到这里
void init()
{
    OLED_Init(&hi2c1); // 初始化OLED
    OLED_Clear();      // 清屏
}

// 主循环放到这里
void fun_while()
{
    /* 第一行：中英文混合显示 */
	OLED_ShowChineseString(0, 0, (unsigned char *)"应到实到:hallo");

    /* 第二行：英文显示 */
    OLED_DrawString(0, 16, "OLED Display", 16, 1);

    /* 第三行：中英文混排 */
    OLED_DrawChinese16x16(0, 32, 6, 1);  // "中"
    OLED_DrawChinese16x16(16, 32, 7, 1); // "国"
    OLED_DrawString(32, 32, " OLED", 16, 1);

    /* 第四行：显示屏幕信息 */
    OLED_DrawChinese16x16(0, 48, 8, 1);   // "显"
    OLED_DrawChinese16x16(16, 48, 9, 1);  // "示"
    OLED_DrawChinese16x16(32, 48, 10, 1); // "屏"
    OLED_DrawString(48, 48, " 128x64", 16, 1);

    OLED_Update(); // 更新显示

}

