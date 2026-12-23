/**
 ******************************************************************************
 * @file    tb6612_channel.h
 * @brief   单路 TB6612FNG 直流电机驱动通道抽象模块（STM32F103C8T6 免焊核心板版）
 *
 * @note    【学习说明】
 *          本方案使用 1 块 STM32F103C8T6 核心板 + 2 块紫色 D24A 四路 TB6612 模块，
 *          共驱动 6 路执行器（2 个履带电机 + 1 个云台 N20 电机 + 3 个电动推杆）。
 *          所有 6 路底层驱动逻辑完全一致，统一复用本模块。
 *
 *          TB6612 真值表（两块 D24A 的 STBY 均短接各自板载 3V3 常开使能）：
 *            IN1=1, IN2=0 -> 正转 (Forward)，PWM 决定转速
 *            IN1=0, IN2=1 -> 反转 (Reverse)，PWM 决定转速
 *            IN1=0, IN2=0 -> 自由滑行停止 (Coast)
 *            IN1=1, IN2=1 -> 电子短接刹车 (Brake)
 ******************************************************************************
 */

#ifndef __TB6612_CHANNEL_H
#define __TB6612_CHANNEL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

/**
 * @brief PWM 占空比最大值（与 CubeMX 中 TIM3/TIM4 的 Period = 999 对应）
 *        设置范围：-1000 ~ +1000
 *        PWM 频率：72MHz / (3+1) / (999+1) = 18kHz（位于 10~20kHz 无啸叫区间）
 */
#define TB6612_SPEED_MAX    (1000)

typedef struct
{
    TIM_HandleTypeDef *htim;          /*!< PWM 定时器句柄（&htim3 或 &htim4） */
    uint32_t           tim_channel;   /*!< PWM 定时器通道（TIM_CHANNEL_1~4） */
    GPIO_TypeDef      *in1_port;      /*!< 方向引脚 IN1 端口 */
    uint16_t           in1_pin;       /*!< 方向引脚 IN1 编号 */
    GPIO_TypeDef      *in2_port;      /*!< 方向引脚 IN2 端口 */
    uint16_t           in2_pin;       /*!< 方向引脚 IN2 编号 */
    bool               invert_dir;    /*!< 是否软件反转方向（适配双齿轮反向或接反线） */
    int16_t            current_speed; /*!< 当前逻辑速度缓存（-1000 ~ +1000） */
} TB6612_Channel_t;

void    TB6612_Init(TB6612_Channel_t *ch);
void    TB6612_SetSpeed(TB6612_Channel_t *ch, int16_t speed);
void    TB6612_Stop(TB6612_Channel_t *ch);
void    TB6612_Brake(TB6612_Channel_t *ch);
int16_t TB6612_GetSpeed(const TB6612_Channel_t *ch);

#ifdef __cplusplus
}
#endif

#endif /* __TB6612_CHANNEL_H */
