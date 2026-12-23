/**
 ******************************************************************************
 * @file    edf_fan.h
 * @brief   独立供电航模涵道风扇（无刷电调 ESC）50Hz 信号控制模块（C8T6 PB9）
 *
 * @note    【硬件接线规范（重要安全必看！）】
 *          航模无刷电调 (ESC) 有一根 3 针杜邦插头（白/黄=信号，红=+5V BEC，黑/棕=GND）：
 *            1. 信号线（白/黄/橙） → 接 C8T6 空闲脚 PB9
 *            2. 地线（黑/棕 GND）  → 接面包板公共 GND 蓝轨（必须共地！只接一根信号线无法工作）
 *            3. 中间红线（+5V BEC）→ 严禁接入！悬空或用胶布绝缘包好（防与 D24A #1 的 5V 互灌）
 *          电调粗电源线独立接航模电池即可。
 *
 *          【定时精度说明】
 *          复用 TIM4 的 18kHz 更新中断（不改变 PB6/PB7 推杆 PWM 频率），精确分频产生：
 *            - 周期：360 ticks / 18kHz = 20.000 ms（标准 50.000 Hz 航模电调频率）
 *            - 0% 油门（停止/解锁）：18 ticks = 1.000 ms (1000 us)
 *            - 100% 油门（满转速） ：36 ticks = 2.000 ms (2000 us)
 *
 *          【控制逻辑】
 *          - 仅当【挡位为正（1 ~ 4 档）】且【按住油门 RT】且【未踩刹车 LT】时启动风扇：
 *              1 档 -> 25%，2 档 -> 50%，3 档 -> 75%，4 档 -> 100%（直接满转速！）
 *          - P 档、倒挡（-1~-4）、松开油门、踩刹车、开机自检、信号丢失 -> 立刻归零 (1000us) 停转！
 ******************************************************************************
 */

#ifndef __EDF_FAN_H
#define __EDF_FAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * 【★ 涵道风扇四档油门百分比参数区 — 调试风力梯度改这里 ★】
 * 范围：0 ~ 100（单位：%，对应电调脉宽 1000us ~ 2000us）
 * ============================================================================ */

/** 涵道风扇信号引脚定义（占用 hardware (simplified).md 中预留的 PB9） */
#define EDF_FAN_GPIO_Port       GPIOB
#define EDF_FAN_Pin             GPIO_PIN_9

/** 正挡位 1~4 档按住油门时的目标风扇油门百分比 (%) */
#define EDF_THROTTLE_G1         (25U)   /*!< 1 档：低速起风 (约 1250us) */
#define EDF_THROTTLE_G2         (50U)   /*!< 2 档：中速推进 (1500us) */
#define EDF_THROTTLE_G3         (75U)   /*!< 3 档：高速强推 (约 1750us) */
#define EDF_THROTTLE_G4         (100U)  /*!< 4 档：直接满转速！(2000us) */

/**
 * @brief 油门斜坡速率（每 20ms 周期最大变化百分比，1~100）
 *        - 默认 25：0% → 100% 约 0.08 秒，既干脆利落又避免瞬间拉垮独立电池电压
 *        - 若想完全无缓冲瞬间跳变，改为 100 即可
 */
#define EDF_RAMP_STEP_PCT       (25U)

/**
 * @brief 初始化 PB9 信号引脚与 TIM4 18kHz 更新中断，并持续输出 1000us (0%) 供无刷电调上电解锁
 */
void EdfFan_Init(void);

/**
 * @brief 按底盘挡位与油门/刹车状态更新涵道风扇转速（每 20ms 调用一次）
 * @param gear       当前挡位（-4 ~ +4，0 为 P 档；仅 >0 时允许启动）
 * @param rt_pressed true=按住油门 RT
 * @param lt_pressed true=按住刹车 LT（刹车时强制停转）
 */
void EdfFan_Update(int8_t gear, bool rt_pressed, bool lt_pressed);

/**
 * @brief 立即急停风扇（立刻输出 1000us = 0% 油门，用于信号丢失/安全保护）
 */
void EdfFan_EmergencyStop(void);

/**
 * @brief 获取当前实际输出的风扇油门百分比 (0 ~ 100%)
 */
uint8_t EdfFan_GetThrottlePct(void);

/**
 * @brief 供 TIM4_IRQHandler 调用的 18kHz 精准脉宽翻转函数（不要在主循环手动调用）
 */
void EdfFan_Tim4IsrTick(void);

#ifdef __cplusplus
}
#endif

#endif /* __EDF_FAN_H */
