#include "FunMain.h"
#include "stm32f1xx_hal.h"
#include "bsp_oled.h"
#include "bsp_syn6288.h"
#include "hc05.h"
#include <string.h>
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;			/* OLED使用的I2C */
//extern UART_HandleTypeDef huart1;   /* 串口1用于HC-05 */
//extern UART_HandleTypeDef huart2;   /* SYN6288使用的串口2 (PA2-TX, PA3-RX) */
uint32_t data_stat  ;
// 状态机步骤定义
typedef enum {
    STEP_TEST_AT = 0,        // 步骤1：测试AT指令
    STEP_GET_VERSION,        // 步骤2：获取版本信息
    STEP_SCAN_DEVICE,        // 步骤3：扫描蓝牙设备
    STEP_DONE                // 所有步骤完成，保持最后界面
} Step_t;

static Step_t currentStep = STEP_TEST_AT;
static uint32_t stepStartTime = 0;
static char stepResult[32] = {0};

// 辅助函数：更新OLED显示某一步骤的内容
static void ShowStep1_AT(void) {
    OLED_Clear();
    OLED_DrawString(0, 0, "[Step 1] AT Test", 16, 1);
    OLED_DrawString(0, 24, stepResult, 12, 1);
    OLED_DrawString(0, 48, "Waiting...", 12, 1);
    OLED_Update();
}

static void ShowStep2_Version(void) {
    OLED_Clear();
    OLED_DrawString(0, 0, "[Step 2] Version", 16, 1);
    OLED_DrawString(0, 24, stepResult, 12, 1);
    OLED_DrawString(0, 48, "Getting info...", 12, 1);
    OLED_Update();
}

static void ShowStep3_Scan(void) {
    OLED_Clear();
    OLED_DrawString(0, 0, "[Step 3] Scan", 16, 1);
    OLED_DrawString(0, 24, stepResult, 12, 1);
    OLED_DrawString(0, 48, "Searching...", 12, 1);
    OLED_Update();
}

// 初始化函数
void vFunInit(void) {
    // 初始化
    OLED_Init(&hi2c1);
    BSP_SYN6288_Init();
    OLED_Clear();
    OLED_Update();
	    // 定义变量
    
}
int a = 10;  // 实到人数（变量）
// 主循环：按步骤执行，每步完成后显示结果并延时进入下一步
void vFunLoop(void) {
        // ===================== 核心用法：播报带变量的文本 =====================
        // 播报：应到10人，实到8人
        BSP_SYN6288_PlayFormatted("易炳淋10人，实到%d人", a);
        
        // OLED同步显示变量（独立控制）
        char oled_buf[32];
        sprintf(oled_buf, "应到10人，实到%d人", a);
        OLED_ShowChineseString(0, 0, (uint8_t *)oled_buf);
        OLED_Update();

        HAL_Delay(3000);

        // 修改变量，测试播报
        a = 5;
        BSP_SYN6288_PlayFormatted("应到10人，实到%d人", a);
        HAL_Delay(3000);
}