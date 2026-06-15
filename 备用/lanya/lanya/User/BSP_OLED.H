/**
 ******************************************************************************
 * @file           : BSP_OLED.H
 * @brief          : OLED显示屏驱动头文件 (0.96寸 128*64, I2C通讯)
 * @author         :
 * @date           :
 * @version        : V1.0
 * @description    : 支持ASCII字符和16x16中文字符显示
 ******************************************************************************
 */

#ifndef __BSP_OLED_H
#define __BSP_OLED_H

#include "stm32f1xx_hal.h"
#include <string.h>
#include "stdio.h"    // vsnprintf函数声明
#include "stdarg.h"  // 添加这行，用于可变参数处理
/* OLED硬件参数配置 */
#define OLED_I2C_ADDR 0x78                         /* I2C从设备地址 (SA0=0) */
#define OLED_WIDTH 128                             /* OLED宽度 */
#define OLED_HEIGHT 64                             /* OLED高度 */
#define OLED_PAGES 8                               /* 页数 (64/8=8页) */
#define OLED_BUFFER_SIZE (OLED_WIDTH * OLED_PAGES) /* 显示缓冲区大小 */

/* SSD1306命令定义 */
#define OLED_SET_CONTRAST 0x81           /* 设置对比度 */
#define OLED_DISPLAY_ALL_ON 0xA5         /* 全部点亮 */
#define OLED_DISPLAY_ALL_OFF 0xA4        /* 恢复正常显示 */
#define OLED_DISPLAY_NORMAL 0xA6         /* 正常显示 */
#define OLED_DISPLAY_INVERT 0xA7         /* 反显 */
#define OLED_DISPLAY_OFF 0xAE            /* 关闭显示 */
#define OLED_DISPLAY_ON 0xAF             /* 开启显示 */
#define OLED_SET_DISPLAY_START_LINE 0x40 /* 设置显示起始行 */
#define OLED_SET_SEGMENT_REMAP 0xA0      /* 段地址重映射 */
#define OLED_SET_MULTIPLEX_RATIO 0xA8    /* 设置多路复用比率 */
#define OLED_SET_COM_SCAN_DIR 0xC0       /* COM扫描方向 */
#define OLED_SET_DISPLAY_OFFSET 0xD3     /* 设置显示偏移 */
#define OLED_SET_COM_PINS 0xDA           /* 设置COM引脚配置 */
#define OLED_SET_DISPLAY_CLOCK 0xD5      /* 设置显示时钟 */
#define OLED_SET_PRECHARGE 0xD9          /* 设置预充电周期 */
#define OLED_SET_VCOM_DETECT 0xDB        /* 设置VCOM检测 */
#define OLED_SET_CHARGE_PUMP 0x8D        /* 设置电荷泵 */
#define OLED_SET_MEMORY_MODE 0x20        /* 设置内存模式 */
#define OLED_SET_COLUMN_ADDR 0x21        /* 设置列地址 */
#define OLED_SET_PAGE_ADDR 0x22          /* 设置页地址 */

/* 函数声明 */

/**
 * @brief  OLED初始化函数
 * @param  hi2c: I2C句柄指针
 * @retval 无
 */
void OLED_Init(I2C_HandleTypeDef *hi2c);

/**
 * @brief  清屏函数
 * @param  无
 * @retval 无
 */
void OLED_Clear(void);

/**
 * @brief  更新显示
 * @param  无
 * @retval 无
 */
void OLED_Update(void);

/**
 * @brief  画点函数
 * @param  x: X坐标 (0-127)
 * @param  y: Y坐标 (0-63)
 * @param  color: 颜色 (0:黑色, 1:白色)
 * @retval 无
 */
void OLED_DrawPixel(uint8_t x, uint8_t y, uint8_t color);

/**
 * @brief  绘制ASCII字符
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  chr: 字符
 * @param  size: 字体大小 (12/16/24)
 * @param  mode: 显示模式 (0:反显, 1:正显)
 * @retval 无
 */
void OLED_DrawChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size, uint8_t mode);

/**
 * @brief  绘制16x16中文字符
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  index: 汉字在字库中的索引
 * @param  mode: 显示模式 (0:反显, 1:正显)
 * @retval 无
 */
void OLED_DrawChinese16x16(uint8_t x, uint8_t y, uint8_t index, uint8_t mode);

/**
 * @brief  绘制ASCII字符串
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  str: 字符串指针
 * @param  size: 字体大小 (12/16/24)
 * @param  color: 显示模式 (0:反显, 1:正显)
 * @retval 无
 * @note   只支持ASCII字符(32-127)，中英文混排需分别调用OLED_DrawString和OLED_DrawChinese16x16
 */
void OLED_DrawString(uint8_t x, uint8_t y, char *str, uint8_t size, uint8_t color);

/**
 * @brief  绘制直线
 * @param  x0: 起点X坐标
 * @param  y0: 起点Y坐标
 * @param  x1: 终点X坐标
 * @param  y1: 终点Y坐标
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color);

/**
 * @brief  绘制矩形(空心)
 * @param  x: 左上角X坐标
 * @param  y: 左上角Y坐标
 * @param  w: 宽度
 * @param  h: 高度
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);

/**
 * @brief  绘制矩形(实心)
 * @param  x: 左上角X坐标
 * @param  y: 左上角Y坐标
 * @param  w: 宽度
 * @param  h: 高度
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color);

/**
 * @brief  绘制圆形
 * @param  x0: 圆心X坐标
 * @param  y0: 圆心Y坐标
 * @param  r: 半径
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawCircle(uint8_t x0, uint8_t y0, uint8_t r, uint8_t color);

/**
 * @brief  设置对比度
 * @param  contrast: 对比度值 (0-255)
 * @retval 无
 */
void OLED_SetContrast(uint8_t contrast);
/**
 * @brief  绘制中英文混合字符串（支持GB2312编码）
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  str: 字符串指针（GB2312编码）
 * @param  size: 字体大小 (12/16/24，中文固定使用16x16)
 * @param  color: 显示模式 (0:反显, 1:正显)
 * @retval 无
 * @note   支持GB2312编码的中英文混合字符串显示
 */
void OLED_DrawMixedString(uint8_t x, uint8_t y, char *str, uint8_t size, uint8_t color);
/**
 * @brief  OLED显示中英文混合字符串（类似SSD1306_ShowChineseString风格，GB2312编码）
 * @param  Column 列位置，范围：0~127
 * @param  Line 行位置，范围：0~63
 * @param  u8String 要显示的字符串（GB2312编码）
 * @retval 无
 */
void OLED_ShowChineseString(unsigned char Column, unsigned char Line, unsigned char *u8String);


/**
 * @brief  OLED格式化输出函数（支持中英文混合和变量）
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  size: 字体大小 (12/16/24，中文固定使用16x16)
 * @param  color: 显示模式 (0:反显, 1:正显)
 * @param  format: 格式化字符串（GB2312编码）
 * @param  ...: 可变参数列表
 * @retval 无
 * @note   支持printf风格的格式化输出，如：OLED_Printf(0, 0, 16, 1, "温度: %d℃", temperature);
 */
void OLED_Printf(uint8_t x, uint8_t y, uint8_t size, uint8_t color, const char *format, ...);
/**
 * @brief  OLED简化版格式化输出函数（默认16号字体，正显）
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  format: 格式化字符串（GB2312编码）
 * @param  ...: 可变参数列表
 * @retval 无
 * @note   最常用的版本，默认使用16号字体，正显模式
 *         使用示例：OLED_printf(0, 0, "你好%d", a);
 */
void OLED_printf(uint8_t x, uint8_t y, const char *format, ...);
/* 外部变量声明 */
extern uint8_t OLED_Buffer[OLED_WIDTH][OLED_PAGES];

#endif /* __BSP_OLED_H */
