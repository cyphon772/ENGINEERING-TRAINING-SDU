/**
 ******************************************************************************
 * @file    tb6612_channel.h
 * @brief   单路 TB6612FNG 直流电机驱动通道抽象模块（底层公共驱动）
 *
 * @note    【学习说明】
 *          本挖掘机主控板使用了 2 块紫色 D24A 四路 TB6612 模块，共驱动 6 个直流电机
 *          （2个履带电机 + 1个云台N20电机 + 3个电动丝杆）。
 *          因为这 6 路电机的底层控制方式完全相同（都是 1路PWM调速 + IN1/IN2方向控制），
 *          所以我们把“单路 TB6612 通道”抽离成一个通用模块，上层的履带、云台、丝杆模块
 *          都直接复用它，避免写 6 份重复代码。
 *
 *          TB6612 真值表（STBY 已在硬件上短接 3.3V 常开使能）：
 *            IN1=1, IN2=0 -> 正转 (Forward)，PWM 决定转速
 *            IN1=0, IN2=1 -> 反转 (Reverse)，PWM 决定转速
 *            IN1=0, IN2=0 -> 自由滑行停止 (Coast / 惯性停)
 *            IN1=1, IN2=1 -> 电子短接刹车 (Brake / 急停抱死)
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
 *        设置范围：-1000 ~ +1000（负值反转，正值正转，0 停止）
 *        定时器频率：72MHz / (3+1) / (999+1) = 18kHz（位于 10~20kHz 无啸叫区间）
 */
#define TB6612_SPEED_MAX    (1000)

/**
 * @brief 单路 TB6612 通道的硬件配置结构体
 *        相当于给每一路电机建立一张“档案卡”，记录它接在哪个定时器和哪些 IO 口上。
 */
typedef struct
{
    TIM_HandleTypeDef *htim;          /*!< PWM 定时器句柄（如 &htim3 或 &htim4） */
    uint32_t           tim_channel;   /*!< PWM 定时器通道（如 TIM_CHANNEL_1） */
    GPIO_TypeDef      *in1_port;      /*!< 方向引脚 IN1 所在端口（如 GPIOC） */
    uint16_t           in1_pin;       /*!< 方向引脚 IN1 编号（如 GPIO_PIN_0） */
    GPIO_TypeDef      *in2_port;      /*!< 方向引脚 IN2 所在端口（如 GPIOC） */
    uint16_t           in2_pin;       /*!< 方向引脚 IN2 编号（如 GPIO_PIN_1） */
    bool               invert_dir;    /*!< 是否软件反转方向（true=反转，用于适配接线或齿轮反向） */
    int16_t            current_speed; /*!< 当前速度缓存（-1000 ~ +1000），便于查询状态 */
} TB6612_Channel_t;

/**
 * @brief  初始化单路 TB6612 通道（启动对应 PWM 输出并默认停机）
 * @param  ch 指向通道结构体的指针
 */
void TB6612_Init(TB6612_Channel_t *ch);

/**
 * @brief  设置电机速度与方向
 * @param  ch    指向通道结构体的指针
 * @param  speed 目标速度，范围 [-1000, +1000]
 *               > 0 : 正转
 *               < 0 : 反转
 *               = 0 : 自由停止（滑行）
 */
void TB6612_SetSpeed(TB6612_Channel_t *ch, int16_t speed);

/**
 * @brief  自由滑行停止（IN1=0, IN2=0, PWM=0）
 * @param  ch 指向通道结构体的指针
 */
void TB6612_Stop(TB6612_Channel_t *ch);

/**
 * @brief  电子刹车/急停（IN1=1, IN2=1, PWM=0）
 * @param  ch 指向通道结构体的指针
 */
void TB6612_Brake(TB6612_Channel_t *ch);

/**
 * @brief  获取该通道当前设定的速度值
 * @param  ch 指向通道结构体的指针
 * @retval 当前速度 [-1000, +1000]
 */
int16_t TB6612_GetSpeed(const TB6612_Channel_t *ch);

#ifdef __cplusplus
}
#endif

#endif /* __TB6612_CHANNEL_H */
