/**
 ******************************************************************************
 * @file           : bsp_OLED.C
 * @brief          : OLED显示屏驱动 (0.96寸 128*64, I2C通讯)
 * @author         :
 * @date           :
 * @version        : V1.0
 * @description    : 支持ASCII字符(12x6/16x8/24x12)和16x16中文字符显示
 ******************************************************************************
 * @attention
 *
 * 硬件连接:
 * - SCL -> PB8 (I2C1_SCL)
 * - SDA -> PB9 (I2C1_SDA)
 * - VCC -> 3.3V
 * - GND -> GND
 *
 ******************************************************************************
 */

#include "bsp_oled.h"
#include "font.h"
#include "stdlib.h"
#include "stdio.h"    // vsnprintf函数声明
#include "stdarg.h"  // 添加这行，用于可变参数处理
/**
 * @brief  I2C句柄指针
 */
static I2C_HandleTypeDef *hi2c_oled = NULL;

/**
 * @brief  OLED显示缓冲区
 * @note   128*64 = 8192 bits = 1024 bytes
 *         按页存储，每页8行，共8页
 */
uint8_t OLED_Buffer[OLED_WIDTH][OLED_PAGES];

/**
 * @brief  向OLED写入命令
 * @param  cmd: 命令字节
 * @retval HAL状态
 */
static HAL_StatusTypeDef OLED_WriteCommand(uint8_t cmd)
{
  return HAL_I2C_Mem_Write(hi2c_oled, OLED_I2C_ADDR, 0x00, 1, &cmd, 1, 100);
}

/**
 * @brief  向OLED写入数据
 * @param  data: 数据指针
 * @param  size: 数据大小
 * @retval HAL状态
 */
static HAL_StatusTypeDef OLED_WriteData(uint8_t *data, uint16_t size)
{
  return HAL_I2C_Mem_Write(hi2c_oled, OLED_I2C_ADDR, 0x40, 1, data, size, 100);
}

/**
 * @brief  OLED初始化函数
 * @param  hi2c: I2C句柄指针
 * @retval 无
 * @note   使用前需确保I2C已初始化
 */
void OLED_Init(I2C_HandleTypeDef *hi2c)
{
  hi2c_oled = hi2c;

  HAL_Delay(100); /* 等待OLED电源稳定 */

  /* 初始化命令序列 - 参考SSD1306数据手册 */
  OLED_WriteCommand(OLED_DISPLAY_OFF);                   /* 关闭显示 */
  OLED_WriteCommand(OLED_SET_DISPLAY_CLOCK);             /* 设置显示时钟分频/振荡器频率 */
  OLED_WriteCommand(0x80);                               /* 设置分频比和振荡器频率 */
  OLED_WriteCommand(OLED_SET_MULTIPLEX_RATIO);           /* 设置多路复用比率 */
  OLED_WriteCommand(0x3F);                               /* 64路复用 */
  OLED_WriteCommand(OLED_SET_DISPLAY_OFFSET);            /* 设置显示偏移 */
  OLED_WriteCommand(0x00);                               /* 无偏移 */
  OLED_WriteCommand(OLED_SET_DISPLAY_START_LINE | 0x00); /* 设置显示起始行 */
  OLED_WriteCommand(OLED_SET_CHARGE_PUMP);               /* 设置电荷泵 */
  OLED_WriteCommand(0x14);                               /* 开启电荷泵 */
  OLED_WriteCommand(OLED_SET_MEMORY_MODE);               /* 设置内存模式 */
  OLED_WriteCommand(0x02);                               /* 页地址模式 */
  OLED_WriteCommand(OLED_SET_COM_SCAN_DIR | 0x08);       /* COM扫描方向 */
  OLED_WriteCommand(OLED_SET_SEGMENT_REMAP | 0x01);      /* 段地址重映射 */
  OLED_WriteCommand(OLED_SET_COM_PINS);                  /* 设置COM引脚配置 */
  OLED_WriteCommand(0x12);                               /* 交替COM引脚配置 */
  OLED_WriteCommand(OLED_SET_CONTRAST);                  /* 设置对比度 */
  OLED_WriteCommand(0xEF);                               /* 高对比度 */
  OLED_WriteCommand(OLED_SET_PRECHARGE);                 /* 设置预充电周期 */
  OLED_WriteCommand(0xF1);                               /* 预充电周期设置 */
  OLED_WriteCommand(OLED_SET_VCOM_DETECT);               /* 设置VCOMH电压检测 */
  OLED_WriteCommand(0x30);                               /* VCOMH设置 */
  OLED_WriteCommand(OLED_DISPLAY_ALL_OFF);               /* 恢复正常显示 */
  OLED_WriteCommand(OLED_DISPLAY_NORMAL);                /* 正常显示模式 */
  OLED_WriteCommand(OLED_DISPLAY_ON);                    /* 开启显示 */

  HAL_Delay(100); /* 等待显示稳定 */
}

/**
 * @brief  清屏函数
 * @param  无
 * @retval 无
 * @note   将显示缓冲区清零，需调用OLED_Update()刷新显示
 */
void OLED_Clear(void)
{
  memset(OLED_Buffer, 0x00, OLED_BUFFER_SIZE);
}

/**
 * @brief  更新显示
 * @param  无
 * @retval 无
 * @note   将缓冲区数据写入OLED显示RAM
 */
void OLED_Update(void)
{
  uint8_t i, n;
  for (i = 0; i < 8; i++) /* 遍历8页 */
  {
    OLED_WriteCommand(0xB0 + i); /* 设置页地址 */
    OLED_WriteCommand(0x00);     /* 设置低列地址 */
    OLED_WriteCommand(0x10);     /* 设置高列地址 */
    for (n = 0; n < 128; n++)
      OLED_WriteData(&(OLED_Buffer[n][i]), 1); /* 写入列数据 */
  }
}

/**
 * @brief  画点函数
 * @param  x: X坐标 (0-127)
 * @param  y: Y坐标 (0-63)
 * @param  color: 颜色 (0:黑色, 1:白色)
 * @retval 无
 */
void OLED_DrawPixel(uint8_t x, uint8_t y, uint8_t color)
{
  if (x >= OLED_WIDTH || y >= OLED_HEIGHT)
    return;

  if (color)
    OLED_Buffer[x][(y / 8)] |= (1 << (y % 8)); /* 置位 */
  else
    OLED_Buffer[x][(y / 8)] &= ~(1 << (y % 8)); /* 清零 */
}

/**
 * @brief  绘制ASCII字符
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  chr: 字符
 * @param  size: 字体大小 (12/16/24)
 * @param  mode: 显示模式 (0:反显, 1:正显)
 * @retval 无
 */
void OLED_DrawChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size, uint8_t mode)
{
  uint8_t temp, t, t1;
  uint8_t y0 = y;
  uint8_t csize = (size / 8 + ((size % 8) ? 1 : 0)) * (size / 2); /* 计算字符占用字节数 */
  chr = chr - ' ';                                                /* 获取偏移量 */

  for (t = 0; t < csize; t++)
  {
    if (size == 12)
      temp = ascii_1206[chr][t]; /* 12x6字体 */
    else if (size == 16)
      temp = ascii_1608[chr][t]; /* 16x8字体 */
    else if (size == 24)
      temp = ascii_2412[chr][t]; /* 24x12字体 */
    else
      return;

    for (t1 = 0; t1 < 8; t1++)
    {
      if (temp & 0x80)
        OLED_DrawPixel(x, y, mode);
      else
        OLED_DrawPixel(x, y, !mode);

      temp <<= 1;
      y++;
      if ((y - y0) == size)
      {
        y = y0;
        x++;
        break;
      }
    }
  }
}

/**
 * @brief  绘制16x16中文字符
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  index: 汉字在字库中的索引
 * @param  mode: 显示模式 (0:反显, 1:正显)
 * @retval 无
 * @note   中文字库在font.h中的FontHzk数组定义
 */
void OLED_DrawChinese16x16(uint8_t x, uint8_t y, uint8_t index, uint8_t mode)
{
  uint8_t t, t1;
  uint8_t y0 = y;

  for (t = 0; t < 32; t++) /* 每个汉字占用32字节 */
  {
    uint8_t temp = FontHzk[index][t];

    for (t1 = 0; t1 < 8; t1++)
    {
      if (temp & 0x80)
        OLED_DrawPixel(x, y, mode);
      else
        OLED_DrawPixel(x, y, !mode);

      temp <<= 1;
      y++;

      if ((y - y0) == 16) /* 16行 */
      {
        y = y0;
        x++;
        break;
      }
    }
  }
}

/**
 * @brief  绘制ASCII字符串
 * @param  x: X起始坐标
 * @param  y: Y起始坐标
 * @param  str: 字符串指针
 * @param  size: 字体大小 (12/16/24)
 * @param  color: 显示模式 (0:反显, 1:正显)
 * @retval 无
 * @note   只支持ASCII字符(32-127)
 */
void OLED_DrawString(uint8_t x, uint8_t y, char *str, uint8_t size, uint8_t color)
{
  uint8_t temp_x = x;
  uint8_t temp_y = y;
  uint8_t char_width = size / 2;

  while (*str)
  {
    /* ASCII字符 */
    OLED_DrawChar(temp_x, temp_y, *str, size, color);
    temp_x += char_width;
    str++;

    /* 自动换行 */
    if (*str && (temp_x + char_width > OLED_WIDTH))
    {
      temp_x = 0;
      temp_y += size;
    }
  }
}

/**
 * @brief  绘制直线
 * @param  x0: 起点X坐标
 * @param  y0: 起点Y坐标
 * @param  x1: 终点X坐标
 * @param  y1: 终点Y坐标
 * @param  color: 颜色
 * @retval 无
 * @note   使用Bresenham算法
 */
void OLED_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color)
{
  int16_t dx = abs(x1 - x0);
  int16_t dy = abs(y1 - y0);
  int16_t sx = (x0 < x1) ? 1 : -1;
  int16_t sy = (y0 < y1) ? 1 : -1;
  int16_t err = dx - dy;

  while (1)
  {
    OLED_DrawPixel(x0, y0, color);
    if (x0 == x1 && y0 == y1)
      break;

    int16_t e2 = 2 * err;
    if (e2 > -dy)
    {
      err -= dy;
      x0 += sx;
    }
    if (e2 < dx)
    {
      err += dx;
      y0 += sy;
    }
  }
}

/**
 * @brief  绘制矩形(空心)
 * @param  x: 左上角X坐标
 * @param  y: 左上角Y坐标
 * @param  w: 宽度
 * @param  h: 高度
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color)
{
  OLED_DrawLine(x, y, x + w, y, color);         /* 上边 */
  OLED_DrawLine(x, y + h, x + w, y + h, color); /* 下边 */
  OLED_DrawLine(x, y, x, y + h, color);         /* 左边 */
  OLED_DrawLine(x + w, y, x + w, y + h, color); /* 右边 */
}

/**
 * @brief  绘制矩形(实心)
 * @param  x: 左上角X坐标
 * @param  y: 左上角Y坐标
 * @param  w: 宽度
 * @param  h: 高度
 * @param  color: 颜色
 * @retval 无
 */
void OLED_DrawFilledRectangle(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t color)
{
  uint8_t i, j;

  for (i = 0; i < w; i++)
  {
    for (j = 0; j < h; j++)
    {
      OLED_DrawPixel(x + i, y + j, color);
    }
  }
}

/**
 * @brief  绘制圆形
 * @param  x0: 圆心X坐标
 * @param  y0: 圆心Y坐标
 * @param  r: 半径
 * @param  color: 颜色
 * @retval 无
 * @note   使用中点画圆算法
 */
void OLED_DrawCircle(uint8_t x0, uint8_t y0, uint8_t r, uint8_t color)
{
  int16_t x = r;
  int16_t y = 0;
  int16_t err = 0;

  while (x >= y)
  {
    OLED_DrawPixel(x0 + x, y0 + y, color);
    OLED_DrawPixel(x0 + y, y0 + x, color);
    OLED_DrawPixel(x0 - y, y0 + x, color);
    OLED_DrawPixel(x0 - x, y0 + y, color);
    OLED_DrawPixel(x0 - x, y0 - y, color);
    OLED_DrawPixel(x0 - y, y0 - x, color);
    OLED_DrawPixel(x0 + y, y0 - x, color);
    OLED_DrawPixel(x0 + x, y0 - y, color);

    if (err <= 0)
    {
      y += 1;
      err += 2 * y + 1;
    }
    if (err > 0)
    {
      x -= 1;
      err -= 2 * x + 1;
    }
  }
}

/**
 * @brief  设置对比度
 * @param  contrast: 对比度值 (0-255)
 * @retval 无
 */
void OLED_SetContrast(uint8_t contrast)
{
  OLED_WriteCommand(OLED_SET_CONTRAST);
  OLED_WriteCommand(contrast);
}

/**
 * @brief  根据GB2312编码查找汉字在字库中的索引
 * @param  code: GB2312编码（高字节为区码，低字节为位码）
 * @retval 汉字索引，未找到返回-1
 */
static int8_t OLED_FindChineseIndexGB2312(uint16_t code)
{
    /* 常用汉字GB2312编码映射到字库索引（修正版） */
    switch (code)
    {
    case 0xBBB6: /* 欢 */
        return 0;
    case 0xD3AD: /* 迎（原错误0x8FCE） */
        return 1;
    case 0xC4E3: /* 你 */
        return 2;
    case 0xBAC3: /* 好 */
        return 3;
    case 0xCAC0: /* 世（原错误0xC1F0） */
        return 4;
    case 0xBDE7: /* 界（原错误0xBDF2） */
        return 5;
    case 0xD6D0: /* 中 */
        return 6;
    case 0xB9FA: /* 国 */
        return 7;
    case 0xCFD4: /* 显（原错误0x663E） */
        return 8;
    case 0xCABE: /* 示（原错误0x793A） */
        return 9;
    case 0xC6C1: /* 屏（原错误0x5C4F） */
        return 10;
    case 0xCED2: /* 我 */
        return 11;
    case 0xC3C7: /* 们 */
        return 12;
    case 0xD2D7: /* 易（原错误0x6613） */
        return 13;
    case 0xB1FE: /* 炳（原错误0x67C3） */
        return 14;
    case 0xC1DC: /* 淋（原错误0x6DC4） */
        return 15;
		case 0xD3A6:
				return 16;
		case 0xB5BD:
				return 17;
		case 0xCAB5:
				return 18;
    default:
        return -1;
    }
}

/**
 * @brief  判断是否为GB2312汉字字符
 * @param  c: 字符字节
 * @retval 1: 是汉字首字节, 0: 不是
 */
static uint8_t OLED_IsGB2312Chinese(uint8_t c)
{
  /* GBK汉字区码范围：0x81-0xFE（包含GB2312和扩展区）*/
  return ((c >= 0x81) && (c <= 0xFE)) ? 1 : 0;
}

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
void OLED_DrawMixedString(uint8_t x, uint8_t y, char *str, uint8_t size, uint8_t color)
{
  uint8_t temp_x = x;
  uint8_t temp_y = y;
  uint8_t ascii_width = size / 2;
  uint8_t chinese_width = 16;
  uint8_t chinese_height = 16;

  while (*str)
  {
    /* 判断是否为GB2312汉字（区码范围：0x81-0xFE）*/
    if (OLED_IsGB2312Chinese((uint8_t)*str))
    {
      /* GB2312汉字占2个字节 */
      uint16_t gb2312_code = ((uint8_t)*str << 8) | (uint8_t)*(str + 1);
      int8_t index = OLED_FindChineseIndexGB2312(gb2312_code);

      if (index >= 0)
      {
        OLED_DrawChinese16x16(temp_x, temp_y, (uint8_t)index, color);
      }

      temp_x += chinese_width;
      str += 2;
    }
    else
    {
      /* ASCII字符 */
      OLED_DrawChar(temp_x, temp_y, *str, size, color);
      temp_x += ascii_width;
      str++;
    }

    /* 自动换行 */
    if (*str)
    {
      uint8_t next_width = OLED_IsGB2312Chinese((uint8_t)*str) ? chinese_width : ascii_width;
      if (temp_x + next_width > OLED_WIDTH)
      {
        temp_x = 0;
        temp_y += (size > chinese_height ? size : chinese_height);
      }
    }
  }
}

/**
 * @brief  OLED显示中英文混合字符串（类似SSD1306_ShowChineseString风格，GB2312编码）
 * @param  Column 列位置，范围：0~127
 * @param  Line 行位置，范围：0~63
 * @param  u8String 要显示的字符串（GB2312编码）
 * @retval 无
 */
void OLED_ShowChineseString(unsigned char Column, unsigned char Line, unsigned char *u8String)
{
  unsigned char u8StringList = 0; // 字符串下标

  while (u8String[u8StringList] != '\0')
  {
    // 中文处理（GB2312编码，区码范围：0x81-0xFE）
    if (OLED_IsGB2312Chinese(u8String[u8StringList]))
    {
      uint16_t gb2312_code = ((uint8_t)u8String[u8StringList] << 8) | (uint8_t)u8String[u8StringList + 1];
      int8_t index = OLED_FindChineseIndexGB2312(gb2312_code);

      // 自动换行
      if (Column > OLED_WIDTH - 16)
      {
        Column = 0;
        Line += 16;
      }

      // 显示汉字
      if (index >= 0)
      {
        OLED_DrawChinese16x16(Column, Line, (uint8_t)index, 1);
      }

      Column += 16;
      u8StringList += 2;
    }
    else
    {
      // 英文字符处理
      if (Column > OLED_WIDTH - 8)
      {
        Column = 0;
        Line += 16;
      }
      OLED_DrawChar(Column, Line, u8String[u8StringList], 16, 1);
      Column += 8;
      u8StringList += 1;
    }
  }
}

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
void OLED_Printf(uint8_t x, uint8_t y, uint8_t size, uint8_t color, const char *format, ...)
{
  char buffer[128]; /* 缓冲区大小可根据需要调整 */
  va_list args;
  
  /* 初始化可变参数列表 */
  va_start(args, format);
  
  /* 将格式化后的字符串写入缓冲区 */
  vsnprintf(buffer, sizeof(buffer), format, args);
  
  /* 结束可变参数处理 */
  va_end(args);
  
  /* 调用中英文混合显示函数显示格式化后的字符串 */
  OLED_DrawMixedString(x, y, buffer, size, color);
}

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
void OLED_printf(uint8_t x, uint8_t y, const char *format, ...)
{
  char buffer[128]; /* 缓冲区大小可根据需要调整 */
  va_list args;
  
  /* 初始化可变参数列表 */
  va_start(args, format);
  
  /* 将格式化后的字符串写入缓冲区 */
  vsnprintf(buffer, sizeof(buffer), format, args);
  
  /* 结束可变参数处理 */
  va_end(args);
  
  /* 调用中英文混合显示函数显示格式化后的字符串 */
  OLED_DrawMixedString(x, y, buffer, 16, 1);
}
