#include "FunMain.h"

uint32_t data_stat  ;
// 外部硬件句柄
extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart1;

// 状态机定义
typedef enum {
    STEP_TEST_AT = 0,   // AT通信测试
    STEP_GET_VERSION,   // 读取版本号
    STEP_SCAN_DEVICE,   // 扫描蓝牙设备
    STEP_DONE           // 流程结束
} Step_t;

static Step_t currentStep = STEP_TEST_AT;
static char displayBuffer[4][32];  // OLED显示缓冲区

// 刷新OLED显示
static void OLED_Refresh(void) {
    OLED_Clear();
    OLED_DrawString(0, 0,  displayBuffer[0], 12, 1);
    OLED_DrawString(0, 16, displayBuffer[1], 12, 1);
    OLED_DrawString(0, 32, displayBuffer[2], 12, 1);
    OLED_DrawString(0, 48, displayBuffer[3], 12, 1);
    OLED_Update();
}

// 步骤切换：显示+延时+下一步
static void ShowStepAndWait(uint32_t delayMs) {
    OLED_Refresh();
    HAL_Delay(delayMs);
    currentStep++;
}

// 初始化函数
void vFunInit(void) {
    OLED_Init(&hi2c1);
    OLED_Clear();
    HC05_Init(&huart1);
}

// 主循环函数
void vFunLoop(void) {
    static uint8_t stepDone = 0;
    if (stepDone) return;

    switch (currentStep) {
        // 步骤1：AT指令通信测试
        case STEP_TEST_AT:
            strcpy(displayBuffer[0], "[1] AT Communication");
            strcpy(displayBuffer[1], "Sending AT Command...");
            memset(displayBuffer[2], 0, sizeof(displayBuffer[2]));
            memset(displayBuffer[3], 0, sizeof(displayBuffer[3]));
            OLED_Refresh();

            if (HC05_TestCommunication()) {
                strcpy(displayBuffer[1], "Connect Success OK");
            } else {
                strcpy(displayBuffer[1], "Connect Failed");
            }
            ShowStepAndWait(2000);
            break;

        // 步骤2：读取HC05版本号
        case STEP_GET_VERSION:
            strcpy(displayBuffer[0], "[2] Module Version");
            strcpy(displayBuffer[1], "Reading Firmware...");
            memset(displayBuffer[2], 0, sizeof(displayBuffer[2]));
            memset(displayBuffer[3], 0, sizeof(displayBuffer[3]));
            OLED_Refresh();

            char version[24] = {0};
            if (HC05_GetVersion(version)) {
                snprintf(displayBuffer[1], 32, "Ver : %s", version);
            } else {
                strcpy(displayBuffer[1], "Read Version Fail");
            }
            ShowStepAndWait(2000);
            break;

        // 步骤3：蓝牙扫描，拉长等待、优化界面提示
        case STEP_SCAN_DEVICE:
            strcpy(displayBuffer[0], "[3] Bluetooth Scan");
            strcpy(displayBuffer[1], "Scanning Devices...");
            // 明确提示扫描耗时，给用户心理预期
            strcpy(displayBuffer[2], "Please Wait 8 Second");
            strcpy(displayBuffer[3], "Searching nearby device");
            OLED_Refresh();

            char addr[18] = {0};
            if (HC05_ScanFirstDevice(addr)) {
                strcpy(displayBuffer[1], "Find Bluetooth Device");
                snprintf(displayBuffer[2], 32, "MAC:%s", addr);
                strcpy(displayBuffer[3], "Scan Completed");
            } else {
                strcpy(displayBuffer[1], "No Available Device");
                strcpy(displayBuffer[2], "Scan Ended");
                strcpy(displayBuffer[3], "Try other equipment");
            }
            // 大幅拉长扫描后停留时间，方便查看结果
            ShowStepAndWait(6000);
            stepDone = 1;
            break;

        // 流程结束
        default:
            stepDone = 1;
            break;
    }
}
