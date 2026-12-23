/**
 ******************************************************************************
 * @file    oled_ssd1306.h
 * @brief   0.96寸 128x64 4针 I2C OLED 软件模拟 I2C 驱动模块（C8T6 版）
 *
 * @note    【STM32F103C8T6 硬件对应关系（严格遵循 hardware (simplified).md）】
 *          - VCC : 3.3V
 *          - GND : GND
 *          - SCL : PB15（开漏输出 GPIO_MODE_OUTPUT_OD，模块自带上拉电阻）
 *          - SDA : PB14（开漏输出 GPIO_MODE_OUTPUT_OD，模块自带上拉电阻）
 *          - I2C 地址：0x78（7位地址 0x3C << 1）
 ******************************************************************************
 */

#ifndef __OLED_SSD1306_H
#define __OLED_SSD1306_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define OLED_WIDTH          (128U)
#define OLED_HEIGHT         (64U)
#define OLED_I2C_ADDR       (0x78U)

bool OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_SetInverted(bool inverted);

void OLED_DrawPixel(int16_t x, int16_t y, bool on);
void OLED_DrawHLine(int16_t x, int16_t y, int16_t len, bool on);
void OLED_DrawVLine(int16_t x, int16_t y, int16_t len, bool on);
void OLED_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on);
void OLED_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on);
void OLED_DrawChar(int16_t x, int16_t y, char ch, bool on);
void OLED_DrawString(int16_t x, int16_t y, const char *str, bool on);
void OLED_DrawStringScaled(int16_t x, int16_t y, const char *str, uint8_t scale, bool on);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_SSD1306_H */
