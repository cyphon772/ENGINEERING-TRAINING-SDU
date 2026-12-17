/**
 ******************************************************************************
 * @file    excavator_ui.c
 * @brief   80 年代复古质感 IIC OLED 仪表盘与安全状态显示实现
 ******************************************************************************
 */

#include "excavator_ui.h"
#include "oled_ssd1306.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

/* P 挡底部滚动提示语（尾部留空格方便循环首尾衔接） */
static const char s_park_marquee[] = "On duty, don't get close   ";

/**
 * @brief 绘制 80 年代复古双线四角装饰边框
 */
static void draw_retro_frame(void)
{
    OLED_DrawRect(0, 0, 128, 64, true);
    /* 四角内嵌小方块，营造 80 年代工控 CRT 终端质感 */
    OLED_FillRect(2, 2, 2, 2, true);
    OLED_FillRect(124, 2, 2, 2, true);
    OLED_FillRect(2, 60, 2, 2, true);
    OLED_FillRect(124, 60, 2, 2, true);
}

void ExcavatorUI_ShowStartingUp(uint8_t progress_pct, bool hw_ok, bool ps2_ok, bool blink_phase)
{
    if (progress_pct > 100U) progress_pct = 100U;

    OLED_Clear();
    draw_retro_frame();

    /* 顶部反白复古标题条 */
    OLED_FillRect(4, 3, 120, 9, true);
    OLED_DrawString(10, 4, "EXCAVATOR SYS-86", false);

    /* 核心启动文案（带复古闪烁光标） */
    OLED_DrawString(10, 16, "> STARTING UP", true);
    if (blink_phase)
    {
        OLED_FillRect(90, 16, 5, 7, true);
    }

    /* 硬件与手柄信号检测清单 */
    OLED_DrawString(8, 28, hw_ok  ? "MOT/ACT/TUR : [OK]" : "MOT/ACT/TUR : [..]", true);
    OLED_DrawString(8, 38, ps2_ok ? "PS2 RX LINK : [OK]" : "PS2 RX LINK : WAIT", true);

    /* 底部复古分格进度条 */
    OLED_DrawRect(8, 50, 112, 9, true);
    int16_t fill_w = (int16_t)(((uint16_t)progress_pct * 108U) / 100U);
    if (fill_w > 0)
    {
        OLED_FillRect(10, 52, fill_w, 5, true);
    }

    OLED_Refresh();
}

void ExcavatorUI_ShowReadyFlash(void)
{
    /* 1. 先绘制 "RUN AS USUAL, STANDING BY" 复古待命界面 */
    OLED_Clear();
    draw_retro_frame();

    OLED_FillRect(4, 3, 120, 9, true);
    OLED_DrawString(16, 4, "SELF-CHECK PASS", false);

    OLED_DrawString(16, 20, "RUN AS USUAL,", true);
    OLED_DrawString(22, 31, "STANDING BY", true);

    OLED_DrawHLine(10, 44, 108, true);
    OLED_DrawString(14, 49, "ENTER GEAR [P]...", true);
    OLED_Refresh();

    /* 2. 闪一下屏幕（硬件反色 120ms 再恢复，经典 80 年代 CRT 通电闪屏感） */
    OLED_SetInverted(true);
    HAL_Delay(120U);
    OLED_SetInverted(false);
    HAL_Delay(1000U);
}

void ExcavatorUI_RenderMain(const ChassisState_t *chassis,
                            const ArmState_t *arm,
                            int16_t turret_spd,
                            uint32_t tick_ms)
{
    char buf[24];
    const char *gear_str = Chassis_GearToString(chassis->gear);

    OLED_Clear();

    /* ======================== 左侧：F1 赛车大号挡位框 (x=0..43, y=0..49) ======================== */
    OLED_DrawRect(0, 0, 44, 50, true);
    OLED_FillRect(1, 1, 42, 9, true);
    OLED_DrawString(10, 2, "GEAR", false);

    /* 单字符（P, 1..4）用 3 倍超大像素字；双字符（-1..-4）用 2 倍大像素字居中 */
    if (strlen(gear_str) == 1U)
    {
        OLED_DrawStringScaled(15, 14, gear_str, 3U, true);
    }
    else
    {
        OLED_DrawStringScaled(10, 18, gear_str, 2U, true);
    }

    /* 挡位框底部显示当前加速度步进梯度（方便调试加速度差梯度） */
    if (chassis->gear == CHASSIS_GEAR_PARK)
    {
        OLED_DrawString(10, 40, "PARK", true);
    }
    else
    {
        snprintf(buf, sizeof(buf), "A:%02d", (int)Chassis_GetCurrentAccelStep());
        OLED_DrawString(10, 40, buf, true);
    }

    /* ======================== 右侧：挖臂三推杆参数与实时状态 (x=46..127, y=0..49) ======================== */
    const char *arm_mode_str = "IDL";
    if (arm->mode == ARM_PROG_DIG)       arm_mode_str = "DIG";
    else if (arm->mode == ARM_PROG_LIFT) arm_mode_str = "LFT";

    /* 第 1 行：挖臂模式 + 软限位范围（例如 "ARM:DIG 05-95"） */
    snprintf(buf, sizeof(buf), "ARM:%s %02u-%02u",
             arm_mode_str, (unsigned)arm->limit_min[0], (unsigned)arm->limit_max[0]);
    OLED_DrawString(47, 1, buf, true);
    OLED_DrawHLine(46, 9, 82, true);

    /* 第 2~4 行：A1/A2/A3 挖土速度/抬起速度(百位) + 当前估算行程%（例如 "1:75/95 50%"） */
    for (uint8_t i = 0U; i < 3U; i++)
    {
        uint16_t dig_pct  = (uint16_t)(arm->dig_speed[i] / 10U);
        uint16_t lift_pct = (uint16_t)(arm->lift_speed[i] / 10U);
        uint16_t pos_pct  = (uint16_t)(arm->pos_permille[i] / 10U);
        snprintf(buf, sizeof(buf), "%u:%02u/%02u %3u%%",
                 (unsigned)(i + 1U), (unsigned)dig_pct, (unsigned)lift_pct, (unsigned)pos_pct);
        OLED_DrawString(47, (int16_t)(12 + i * 9), buf, true);
    }

    /* 第 5 行：当前底盘基础速度 & 云台速度 */
    snprintf(buf, sizeof(buf), "V:%3d T:%+4d",
             (int)(chassis->base_speed_mag / 10), (int)(turret_spd / 10));
    OLED_DrawString(47, 41, buf, true);

    /* ======================== 底部：复古状态条 / P 挡滚动警示 (y=51..63) ======================== */
    OLED_DrawHLine(0, 51, 128, true);

    if (chassis->gear == CHASSIS_GEAR_PARK)
    {
        /* P 挡横向循环滚动显示 "On duty, don't get close" */
        uint32_t msg_len = (uint32_t)strlen(s_park_marquee);
        uint32_t offset  = (tick_ms / 180U) % msg_len;
        char view[22];

        for (uint8_t k = 0U; k < 21U; k++)
        {
            view[k] = s_park_marquee[(offset + k) % msg_len];
        }
        view[21] = '\0';
        OLED_DrawString(1, 55, view, true);
    }
    else
    {
        /* 非 P 挡显示 F1 风格油门/速度条与刹车状态 */
        if (chassis->braking)
        {
            OLED_FillRect(1, 54, 24, 9, true);
            OLED_DrawString(3, 55, "BRK", false);
        }
        else if (chassis->accelerating)
        {
            OLED_FillRect(1, 54, 24, 9, true);
            OLED_DrawString(3, 55, "THR", false);
        }
        else
        {
            OLED_DrawString(3, 55, "CST", true);
        }

        /* 速度进度条 (x=28..126) */
        OLED_DrawRect(28, 54, 98, 9, true);
        int16_t bar_w = (int16_t)(((int32_t)chassis->base_speed_mag * 94) / CHASSIS_MAX_SPEED);
        if (bar_w > 0)
        {
            OLED_FillRect(30, 56, bar_w, 5, true);
        }
    }

    OLED_Refresh();
}

void ExcavatorUI_ShowSignalLost(bool blink_phase)
{
    OLED_Clear();
    draw_retro_frame();

    /* 闪烁的 80 年代复古告警横幅 */
    if (blink_phase)
    {
        OLED_FillRect(6, 10, 116, 13, true);
        OLED_DrawString(19, 13, "!! SIGNAL LOST !!", false);
    }
    else
    {
        OLED_DrawRect(6, 10, 116, 13, true);
        OLED_DrawString(19, 13, "!! SIGNAL LOST !!", true);
    }

    OLED_DrawString(14, 30, "ALL MOTORS CUTOFF", true);
    OLED_DrawString(14, 42, "CHECK PS2 2.4G TX", true);
    OLED_DrawString(26, 53, "SAFE LOCK: ON", true);

    OLED_Refresh();
}
