/**
 ******************************************************************************
 * @file    ps2_controller.h
 * @brief   2.4GHz 无线 PS2 手柄驱动模块（软件模拟 SPI，主动断连检测）
 *
 * @note    【硬件对应关系（严格遵循 hardware.md）】
 *          - VCC : 3.3V（严禁接 5V！）
 *          - DAT (DI)  : PD0（上拉输入 GPIO_PULLUP）
 *          - CMD (DO)  : PD1（推挽输出）
 *          - CS  (ATT) : PD2（推挽输出，空闲高电平）
 *          - CLK       : PD3（推挽输出，空闲高电平）
 *
 *          【通信协议说明】
 *          PS2 手柄采用低位先行 (LSB First)、时钟空闲高电平、下降沿发送、
 *          上升沿采样的半双工同步串口（约 125~250kHz）。
 *          每次轮询发送 9 字节，其中：
 *            - 字节 1（模式 ID）：0x73 = 红灯模拟模式（摇杆线性有效），0x41 = 绿灯数字模式
 *            - 字节 2（握手字） ：必须等于 0x5A，否则说明手柄未连接或信号丢失！
 ******************************************************************************
 */

#ifndef __PS2_CONTROLLER_H
#define __PS2_CONTROLLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* 摇杆死区半径（原始值范围 0~255，中心约 128；偏移小于此值视为 0，防止山寨手柄漂移） */
#define PS2_STICK_DEADZONE          (14)

/* 连续通信失败超时时间（毫秒）：超过此时间无合法 0x5A 握手即判定为 SIGNAL LOST */
#define PS2_SIGNAL_LOST_TIMEOUT_MS  (350U)

/* ==================== PS2 按键位掩码定义（16位，1=按下） ==================== */
#define PS2_BTN_SELECT      (1U << 0)
#define PS2_BTN_L3          (1U << 1)
#define PS2_BTN_R3          (1U << 2)
#define PS2_BTN_START       (1U << 3)
#define PS2_BTN_UP          (1U << 4)   /*!< 左十字键 上：挖土后抬起程序 */
#define PS2_BTN_RIGHT       (1U << 5)
#define PS2_BTN_DOWN        (1U << 6)   /*!< 左十字键 下：挖土程序 */
#define PS2_BTN_LEFT        (1U << 7)
#define PS2_BTN_L2          (1U << 8)   /*!< LT 键：刹车 */
#define PS2_BTN_R2          (1U << 9)   /*!< RT 键：油门 */
#define PS2_BTN_L1          (1U << 10)
#define PS2_BTN_R1          (1U << 11)
#define PS2_BTN_TRIANGLE    (1U << 12)  /*!< 三角键 */
#define PS2_BTN_CIRCLE      (1U << 13)  /*!< 圆圈键 */
#define PS2_BTN_CROSS       (1U << 14)  /*!< 叉号键 (X)：降档 */
#define PS2_BTN_SQUARE      (1U << 15)  /*!< 方块键：升档 */

/* 按键语义别名（方便上层代码阅读） */
#define PS2_BTN_RT          PS2_BTN_R2
#define PS2_BTN_LT          PS2_BTN_L2

/**
 * @brief PS2 手柄解析后的状态结构体
 */
typedef struct
{
    bool     connected;         /*!< true=信号正常，false=信号丢失 (SIGNAL LOST) */
    bool     analog_mode;       /*!< true=红灯模拟模式 (0x73)，false=数字模式 (0x41) */
    uint8_t  mode_id;           /*!< 原始模式字节 (0x73 / 0x41) */

    uint16_t buttons;           /*!< 当前按下的按键位掩码（1=按下） */
    uint16_t prev_buttons;      /*!< 上一周期的按键位掩码（用于边沿检测） */
    uint16_t pressed_edge;      /*!< 本周期“刚刚按下”的按键（上升沿，防连发） */

    /* 归一化线性摇杆值：范围 [-1000, +1000]，已做死区滤除 */
    int16_t  lx;                /*!< 左摇杆 X 轴：负=向左，正=向右 */
    int16_t  ly;                /*!< 左摇杆 Y 轴：负=向上，正=向下 */
    int16_t  rx;                /*!< 右摇杆 X 轴：负=向左，正=向右 */
    int16_t  ry;                /*!< 右摇杆 Y 轴：负=向上，正=向下 */

    /* 原始摇杆 AD 值（0~255，便于调试） */
    uint8_t  raw_rx;
    uint8_t  raw_ry;
    uint8_t  raw_lx;
    uint8_t  raw_ly;
} PS2_State_t;

/**
 * @brief 初始化 PS2 手柄引脚并尝试配置进入模拟摇杆模式（红灯模式）
 */
void PS2_Init(void);

/**
 * @brief 周期性轮询一次 PS2 手柄数据（建议每 20ms 调用一次）
 * @param state 输出解析后的手柄状态结构体
 * @retval true 本次通信有效，false 本次通信失败
 */
bool PS2_Poll(PS2_State_t *state);

/**
 * @brief 辅助查询：指定按键是否处于“按住”状态
 */
static inline bool PS2_IsHeld(const PS2_State_t *s, uint16_t btn_mask)
{
    return (s != NULL) && s->connected && ((s->buttons & btn_mask) != 0U);
}

/**
 * @brief 辅助查询：指定按键是否“刚刚按下”（单次触发，用于换挡等）
 */
static inline bool PS2_JustPressed(const PS2_State_t *s, uint16_t btn_mask)
{
    return (s != NULL) && s->connected && ((s->pressed_edge & btn_mask) != 0U);
}

#ifdef __cplusplus
}
#endif

#endif /* __PS2_CONTROLLER_H */
