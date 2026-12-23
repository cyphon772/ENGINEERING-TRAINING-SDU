/**
 ******************************************************************************
 * @file    ps2_controller.h
 * @brief   2.4GHz 无线 PS2 手柄驱动模块（软件模拟 SPI，主动断连检测，C8T6 版）
 *
 * @note    【STM32F103C8T6 硬件对应关系（严格遵循 hardware (simplified).md）】
 *          - VCC       : 3.3V（严禁接 5V，必烧接收器！）
 *          - DAT (DI)  : PB10（上拉输入 GPIO_PULLUP；偶发丢包可外加 4.7k~10k 上拉到 3.3V）
 *          - CMD (DO)  : PB11（推挽输出）
 *          - CS  (ATT) : PB12（推挽输出，空闲高电平）
 *          - CLK       : PB13（推挽输出，空闲高电平）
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

/** 摇杆死区半径（原始值 0~255，中心 128；偏移小于此值视为 0，防止山寨手柄漂移） */
#define PS2_STICK_DEADZONE          (14)

/** 连续无合法 0x5A 握手帧的超时判定（毫秒）：超时即触发 SIGNAL LOST 失控保护 */
#define PS2_SIGNAL_LOST_TIMEOUT_MS  (350U)

/* ==================== PS2 按键位掩码（1=按下） ==================== */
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
#define PS2_BTN_TRIANGLE    (1U << 12)
#define PS2_BTN_CIRCLE      (1U << 13)
#define PS2_BTN_CROSS       (1U << 14)  /*!< 叉号键 (X)：降档 */
#define PS2_BTN_SQUARE      (1U << 15)  /*!< 方块键：升档 */

#define PS2_BTN_RT          PS2_BTN_R2
#define PS2_BTN_LT          PS2_BTN_L2

typedef struct
{
    bool     connected;         /*!< true=信号正常，false=信号丢失 (SIGNAL LOST) */
    bool     analog_mode;       /*!< true=红灯模拟模式 (0x73)，false=绿灯数字模式 (0x41) */
    uint8_t  mode_id;           /*!< 原始模式字节 */

    uint16_t buttons;           /*!< 当前按下的按键位掩码 */
    uint16_t prev_buttons;      /*!< 上周期按键位掩码 */
    uint16_t pressed_edge;      /*!< 本周期刚刚按下的按键（单次触发防连发） */

    int16_t  lx;                /*!< 左摇杆 X 轴 [-1000, +1000]：负=左，正=右 */
    int16_t  ly;                /*!< 左摇杆 Y 轴 [-1000, +1000] */
    int16_t  rx;                /*!< 右摇杆 X 轴 [-1000, +1000]：负=左，正=右 */
    int16_t  ry;                /*!< 右摇杆 Y 轴 [-1000, +1000] */

    uint8_t  raw_rx;
    uint8_t  raw_ry;
    uint8_t  raw_lx;
    uint8_t  raw_ly;
} PS2_State_t;

void PS2_Init(void);
bool PS2_Poll(PS2_State_t *state);

static inline bool PS2_IsHeld(const PS2_State_t *s, uint16_t btn_mask)
{
    return (s != NULL) && s->connected && ((s->buttons & btn_mask) != 0U);
}

static inline bool PS2_JustPressed(const PS2_State_t *s, uint16_t btn_mask)
{
    return (s != NULL) && s->connected && ((s->pressed_edge & btn_mask) != 0U);
}

#ifdef __cplusplus
}
#endif

#endif /* __PS2_CONTROLLER_H */
