/**
 ******************************************************************************
 * @file    oled_ssd1306.c
 * @brief   0.96寸 128x64 SSD1306 OLED 软件 I2C 驱动与 5x7 复古点阵字库实现
 ******************************************************************************
 */

#include "oled_ssd1306.h"
#include "main.h"
#include <string.h>

/* 128 * 64 / 8 = 1024 字节显存（按页组织，每页 8 行像素） */
static uint8_t s_framebuffer[OLED_WIDTH * (OLED_HEIGHT / 8U)];

/* 标准 5x7 复古点阵 ASCII 字库（字符 0x20 ' ' ~ 0x7E '~'，共 95 个字符） */
static const uint8_t s_font5x7[95][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* ' ' */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* '!' */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* '"' */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* '#' */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* '$' */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* '%' */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* '&' */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* ''' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* '(' */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* ')' */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* '*' */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* '+' */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* ',' */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* '-' */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* '.' */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* '/' */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* '0' */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* '1' */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* '2' */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* '3' */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* '4' */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* '5' */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* '6' */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* '7' */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* '8' */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* '9' */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* ':' */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* ';' */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* '<' */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* '=' */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* '>' */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* '?' */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* '@' */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 'A' */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 'B' */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 'C' */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 'D' */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 'E' */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* 'F' */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 'G' */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 'H' */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 'I' */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 'J' */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 'K' */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 'L' */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 'M' */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 'N' */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 'O' */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 'P' */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 'Q' */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 'R' */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 'S' */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 'T' */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 'U' */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 'V' */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 'W' */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 'X' */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* 'Y' */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 'Z' */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* '[' */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* '\' */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* ']' */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* '^' */
    {0x40, 0x40, 0x40, 0x40, 0x40}, /* '_' */
    {0x00, 0x01, 0x02, 0x04, 0x00}, /* '`' */
    {0x20, 0x54, 0x54, 0x54, 0x78}, /* 'a' */
    {0x7F, 0x48, 0x44, 0x44, 0x38}, /* 'b' */
    {0x38, 0x44, 0x44, 0x44, 0x20}, /* 'c' */
    {0x38, 0x44, 0x44, 0x48, 0x7F}, /* 'd' */
    {0x38, 0x54, 0x54, 0x54, 0x18}, /* 'e' */
    {0x08, 0x7E, 0x09, 0x01, 0x02}, /* 'f' */
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, /* 'g' */
    {0x7F, 0x08, 0x04, 0x04, 0x78}, /* 'h' */
    {0x00, 0x44, 0x7D, 0x40, 0x00}, /* 'i' */
    {0x20, 0x40, 0x44, 0x3D, 0x00}, /* 'j' */
    {0x7F, 0x10, 0x28, 0x44, 0x00}, /* 'k' */
    {0x00, 0x41, 0x7F, 0x40, 0x00}, /* 'l' */
    {0x7C, 0x04, 0x18, 0x04, 0x78}, /* 'm' */
    {0x7C, 0x08, 0x04, 0x04, 0x78}, /* 'n' */
    {0x38, 0x44, 0x44, 0x44, 0x38}, /* 'o' */
    {0x7C, 0x14, 0x14, 0x14, 0x08}, /* 'p' */
    {0x08, 0x14, 0x14, 0x18, 0x7C}, /* 'q' */
    {0x7C, 0x08, 0x04, 0x04, 0x08}, /* 'r' */
    {0x48, 0x54, 0x54, 0x54, 0x20}, /* 's' */
    {0x04, 0x3F, 0x44, 0x40, 0x20}, /* 't' */
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, /* 'u' */
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, /* 'v' */
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, /* 'w' */
    {0x44, 0x28, 0x10, 0x28, 0x44}, /* 'x' */
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, /* 'y' */
    {0x44, 0x64, 0x54, 0x4C, 0x44}, /* 'z' */
    {0x00, 0x08, 0x36, 0x41, 0x00}, /* '{' */
    {0x00, 0x00, 0x7F, 0x00, 0x00}, /* '|' */
    {0x00, 0x41, 0x36, 0x08, 0x00}, /* '}' */
    {0x08, 0x08, 0x2A, 0x1C, 0x08}  /* '~' */
};

/* ==================== 软件 I2C 底层时序（PB15=SCL, PB14=SDA） ==================== */
static inline void i2c_delay(void)
{
    /* 约 1us 延时 -> 软件 I2C 速率约 300~400kHz，整屏刷新仅需 ~3ms */
    volatile uint32_t d = 8U;
    while (d > 0U) { d--; }
}

static inline void scl_high(void) { HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_SET);   }
static inline void scl_low(void)  { HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_RESET); }
static inline void sda_high(void) { HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_SET);   }
static inline void sda_low(void)  { HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_RESET); }
static inline bool sda_read(void) { return (HAL_GPIO_ReadPin(OLED_SDA_GPIO_Port, OLED_SDA_Pin) == GPIO_PIN_SET); }

static void i2c_start(void)
{
    sda_high();
    scl_high();
    i2c_delay();
    sda_low();
    i2c_delay();
    scl_low();
}

static void i2c_stop(void)
{
    sda_low();
    scl_high();
    i2c_delay();
    sda_high();
    i2c_delay();
}

/* 发送 1 字节并返回是否收到 ACK */
static bool i2c_write_byte(uint8_t data)
{
    for (uint8_t i = 0U; i < 8U; i++)
    {
        if ((data & 0x80U) != 0U) { sda_high(); }
        else                      { sda_low();  }
        data <<= 1;
        i2c_delay();
        scl_high();
        i2c_delay();
        scl_low();
    }

    /* 第 9 个时钟释放 SDA 读取从机 ACK（开漏模式写高电平即释放总线） */
    sda_high();
    i2c_delay();
    scl_high();
    i2c_delay();
    bool ack = !sda_read();
    scl_low();
    return ack;
}

static bool oled_write_cmd(uint8_t cmd)
{
    bool ack;
    i2c_start();
    ack = i2c_write_byte(OLED_I2C_ADDR);
    i2c_write_byte(0x00U); /* Control byte: Co=0, D/C#=0 -> 写命令 */
    i2c_write_byte(cmd);
    i2c_stop();
    return ack;
}

/* ==================== OLED 初始化与显存操作 ==================== */
bool OLED_Init(void)
{
    HAL_Delay(50U); /* 等待 OLED 电源稳定 */

    bool ack = oled_write_cmd(0xAEU); /* 关闭显示 */
    oled_write_cmd(0xD5U); oled_write_cmd(0x80U); /* 时钟分频 */
    oled_write_cmd(0xA8U); oled_write_cmd(0x3FU); /* 64 行复用 */
    oled_write_cmd(0xD3U); oled_write_cmd(0x00U); /* 显示偏移 0 */
    oled_write_cmd(0x40U);                        /* 起始行 0 */
    oled_write_cmd(0x8DU); oled_write_cmd(0x14U); /* 开启内部电荷泵 */
    oled_write_cmd(0x20U); oled_write_cmd(0x02U); /* 页地址模式 */
    oled_write_cmd(0xA1U);                        /* 左右正常映射 */
    oled_write_cmd(0xC8U);                        /* 上下正常映射 */
    oled_write_cmd(0xDAU); oled_write_cmd(0x12U); /* COM 引脚硬件配置 */
    oled_write_cmd(0x81U); oled_write_cmd(0xCFU); /* 对比度 */
    oled_write_cmd(0xD9U); oled_write_cmd(0xF1U); /* 预充电周期 */
    oled_write_cmd(0xDBU); oled_write_cmd(0x40U); /* VCOMH 电平 */
    oled_write_cmd(0xA4U);                        /* 正常从显存显示 */
    oled_write_cmd(0xA6U);                        /* 正常非反色显示 */
    oled_write_cmd(0xAFU);                        /* 开启显示 */

    OLED_Clear();
    OLED_Refresh();
    return ack;
}

void OLED_Clear(void)
{
    memset(s_framebuffer, 0x00, sizeof(s_framebuffer));
}

void OLED_Refresh(void)
{
    for (uint8_t page = 0U; page < (OLED_HEIGHT / 8U); page++)
    {
        oled_write_cmd((uint8_t)(0xB0U + page)); /* 设置页地址 */
        oled_write_cmd(0x00U);                   /* 设置列低地址 */
        oled_write_cmd(0x10U);                   /* 设置列高地址 */

        i2c_start();
        i2c_write_byte(OLED_I2C_ADDR);
        i2c_write_byte(0x40U);                   /* Control byte: D/C#=1 -> 连续写显存数据 */
        const uint8_t *row = &s_framebuffer[(uint16_t)page * OLED_WIDTH];
        for (uint16_t col = 0U; col < OLED_WIDTH; col++)
        {
            i2c_write_byte(row[col]);
        }
        i2c_stop();
    }
}

void OLED_SetInverted(bool inverted)
{
    oled_write_cmd(inverted ? 0xA7U : 0xA6U);
}

void OLED_DrawPixel(int16_t x, int16_t y, bool on)
{
    if (x < 0 || x >= (int16_t)OLED_WIDTH || y < 0 || y >= (int16_t)OLED_HEIGHT)
    {
        return;
    }

    uint16_t idx  = (uint16_t)((y / 8) * (int16_t)OLED_WIDTH + x);
    uint8_t  mask = (uint8_t)(1U << (y & 7));

    if (on) { s_framebuffer[idx] |= mask; }
    else    { s_framebuffer[idx] &= (uint8_t)(~mask); }
}

void OLED_DrawHLine(int16_t x, int16_t y, int16_t len, bool on)
{
    for (int16_t i = 0; i < len; i++)
    {
        OLED_DrawPixel((int16_t)(x + i), y, on);
    }
}

void OLED_DrawVLine(int16_t x, int16_t y, int16_t len, bool on)
{
    for (int16_t i = 0; i < len; i++)
    {
        OLED_DrawPixel(x, (int16_t)(y + i), on);
    }
}

void OLED_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on)
{
    if (w <= 0 || h <= 0) return;
    OLED_DrawHLine(x, y, w, on);
    OLED_DrawHLine(x, (int16_t)(y + h - 1), w, on);
    OLED_DrawVLine(x, y, h, on);
    OLED_DrawVLine((int16_t)(x + w - 1), y, h, on);
}

void OLED_FillRect(int16_t x, int16_t y, int16_t w, int16_t h, bool on)
{
    for (int16_t dy = 0; dy < h; dy++)
    {
        OLED_DrawHLine(x, (int16_t)(y + dy), w, on);
    }
}

void OLED_DrawChar(int16_t x, int16_t y, char ch, bool on)
{
    if (ch < 0x20 || ch > 0x7E)
    {
        ch = '?';
    }
    const uint8_t *glyph = s_font5x7[(uint8_t)ch - 0x20U];

    for (int16_t col = 0; col < 5; col++)
    {
        uint8_t bits = glyph[col];
        for (int16_t row = 0; row < 7; row++)
        {
            bool pix = ((bits & (1U << row)) != 0U);
            OLED_DrawPixel((int16_t)(x + col), (int16_t)(y + row), on ? pix : !pix);
        }
    }
    /* 字符右侧 1 列间距 */
    if (!on)
    {
        OLED_DrawVLine((int16_t)(x + 5), y, 7, true);
    }
}

void OLED_DrawString(int16_t x, int16_t y, const char *str, bool on)
{
    if (str == NULL) return;
    int16_t cur_x = x;
    while (*str != '\0')
    {
        OLED_DrawChar(cur_x, y, *str, on);
        cur_x = (int16_t)(cur_x + 6);
        str++;
    }
}

void OLED_DrawStringScaled(int16_t x, int16_t y, const char *str, uint8_t scale, bool on)
{
    if (str == NULL || scale == 0U) return;
    int16_t cur_x = x;
    while (*str != '\0')
    {
        char ch = *str;
        if (ch < 0x20 || ch > 0x7E) ch = '?';
        const uint8_t *glyph = s_font5x7[(uint8_t)ch - 0x20U];

        for (int16_t col = 0; col < 5; col++)
        {
            uint8_t bits = glyph[col];
            for (int16_t row = 0; row < 7; row++)
            {
                if ((bits & (1U << row)) != 0U)
                {
                    OLED_FillRect((int16_t)(cur_x + col * (int16_t)scale),
                                  (int16_t)(y + row * (int16_t)scale),
                                  (int16_t)scale, (int16_t)scale, on);
                }
            }
        }
        cur_x = (int16_t)(cur_x + 6 * (int16_t)scale);
        str++;
    }
}
