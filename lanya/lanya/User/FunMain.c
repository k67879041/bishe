#include "FunMain.h"
#include "stm32f1xx_hal.h"
#include "bsp_oled.h"
#include "hc05.h"
#include <string.h>
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart1;
uint32_t data_stat;

// 屏幕状态枚举
typedef enum {
    SCREEN_AT_TEST,
    SCREEN_BLE_SCAN
} ScreenState;

static ScreenState current_screen = SCREEN_AT_TEST;
static uint32_t at_test_timer = 0;
#define AT_TEST_INTERVAL 1000

static HC05_Device_t scan_devices[MAX_DEVICES];
static uint8_t device_num = 0;

void vFunInit(void) {
    OLED_Init(&hi2c1);
    OLED_Clear();
    OLED_printf(0, 0, "===HC05 Tool===");
    OLED_Update();
    HAL_Delay(500);
    
    // HC05初始化（内部已先发送AT测试）
    OLED_printf(0, 16, "Init HC05...");
    OLED_Update();
    
    if(HC05_Init() != HC05_OK)
    {
        OLED_printf(0, 32, "HC05 Init Fail!");
        OLED_Update();
        while(1);
    }
    
    OLED_printf(0, 16, "HC05 Init OK!");
    OLED_Update();
    HAL_Delay(500);
}

static uint8_t HC05_CheckATMode(void)
{
    char response[32];
    return HC05_SendATCommand("AT\r\n", response, 1000);
}

static void Screen_AT_Test(void) {
    if (HAL_GetTick() - at_test_timer >= AT_TEST_INTERVAL) {
        at_test_timer = HAL_GetTick();

        OLED_Clear();
        OLED_printf(0, 0, "Testing AT...");
        OLED_Update();

        if (HC05_CheckATMode() == HC05_OK) {
            OLED_Clear();
            OLED_printf(0, 16, "AT OK!");
            OLED_printf(0, 32, "Enter Scan...");
            OLED_Update();
            HAL_Delay(800);
            current_screen = SCREEN_BLE_SCAN;
        } else {
            OLED_Clear();
            OLED_printf(0, 16, "AT Failed!");
            OLED_printf(0, 32, "Retry...");
            OLED_Update();
        }
    }
}

static void Screen_BLE_Scan(void) {
    static uint8_t scan_done = 0;

    if (!scan_done) {
        OLED_Clear();
        OLED_printf(0, 0, "===BLE SCAN===");
        OLED_printf(0, 16, "Scanning...");
        OLED_Update();

        // 一站式扫描（内部已先AT测试+自动去重）
        HC05_ScanDevices(scan_devices, &device_num, MAX_DEVICES);
        scan_done = 1;
    }

    OLED_Clear();
    OLED_printf(0, 0, "===BLE SCAN===");
    OLED_printf(0, 16, "Found: %d", device_num);

    if (device_num > 0) {
        // 显示第一个设备的地址和信号强度
        OLED_printf(0, 32, "Addr:%s", scan_devices[0].address);
        //OLED_printf(0, 48, "RSSI: %d dBm", scan_devices[0].base.rssi);
    } else {
        OLED_printf(0, 32, "No device found");
    }

    OLED_Update();
}

void vFunLoop(void) {
    switch (current_screen) {
        case SCREEN_AT_TEST:
            Screen_AT_Test();
            break;
        case SCREEN_BLE_SCAN:
            Screen_BLE_Scan();
            break;
        default:
            current_screen = SCREEN_AT_TEST;
    }
}