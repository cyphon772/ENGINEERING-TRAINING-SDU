/**
 ******************************************************************************
 * @file    oled_ssd1306.h
 * @brief   0.96寸 128x64 SSD1306 OLED 软件模拟 I2C 驱动模块（带帧缓冲与复古字体）
 *
 * @note    【硬件对应关系（严格遵循 hardware.md）】
 *          - SCL : PB15（开漏输出 GPIO_MODE_OUTPUT_OD，板载 4.7kΩ 上拉至 3.3V）
 *          - SDA : PB14（开漏输出 GPIO_MODE_OUTPUT_OD，板载 4.7kΩ 上拉至 3.3V）
 *          - I2C 设备地址：0x78（7位地址 0x3C 左移 1 位）
 *
 *          【帧缓冲设计说明】
 *          本驱动在 RAM 中开辟 1024 字节显存（128列 × 8页）。
 *          所有画线、写字、画进度条操作先画在内存里，最后一次性调用 `OLED_Refresh()`
 *          整屏推送到 OLED，画面完全不闪烁，非常适合做 80 年代复古 HUD 仪表盘！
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
#define OLED_I2C_ADDR       (0x78U)   /*!< SSD1306 默认写地址（0x3C << 1） */

/**
 * @brief 初始化 SSD1306 OLED 屏幕并清屏
 * @retval true 检测到屏幕 I2C 应答 (ACK)，false 未检测到应答（仍会安全返回不卡死）
 */
bool OLED_Init(void);

/**
 * @brief 清空显存（全部填充黑色，调用 OLED_Refresh 后生效）
 */
void OLED_Clear(void);

/**
 * @brief 将显存内容整屏刷新到 OLED 硬件
 */
void OLED_Refresh(void);

/**
 * @brief 硬件反色开关（用于开机自检通过时的“80年代复古闪屏”效果）
 * @param inverted true=白底黑字反显，false=正常黑底白字
 */
void OLED_SetInverted(bool inverted);

/**
 * @brief 在显存中画一个像素点
 * @param x, y  坐标 (0..127, 0..63)
 * @param on    true=点亮，false=熄灭
 */
void OLED_DrawPixel(int16_t x, int16_t y, bool on);

/**
 * @brief 画水平线 / 垂直线 / 空心矩形 / 实心矩形
 */
void OLED_DrawHLine(int16_t x, int16_t y, int16_t len, bool on);
void OLED_DrawVLine(int16_t x, int16_t y, int16_t len, bool on);
void OLED_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on);
void OLED_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on);

/**
 * @brief 绘制标准 6x8 复古等宽 ASCII 字符与字符串
 * @param x, y   左上角坐标
 * @param ch/str 字符或以 '\0' 结尾的字符串
 * @param on     true=白字黑底，false=黑字白底（反白高亮）
 */
void OLED_DrawChar(int16_t x, int16_t y, char ch, bool on);
void OLED_DrawString(int16_t x, int16_t y, const char *str, bool on);

/**
 * @brief 按整数倍放大绘制复古像素字符（例如 scale=3 -> 18x24，适合 F1 赛车大号档位显示）
 * @param x, y  左上角坐标
 * @param str   字符串（如 "P", "1", "-4"）
 * @param scale 放大倍数（1, 2, 3, 4）
 * @param on    true=亮色像素
 */
void OLED_DrawStringScaled(int16_t x, int16_t y, const char *str, uint8_t scale, bool on);

#ifdef __cplusplus
}
#endif

#endif /* __OLED_SSD1306_H */
