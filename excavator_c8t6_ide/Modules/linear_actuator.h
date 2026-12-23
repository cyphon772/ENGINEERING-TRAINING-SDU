/**
 ******************************************************************************
 * @file    linear_actuator.h
 * @brief   挖掘机 3 路电动推杆独立驱动模块（IP60-12V-75mm-15S-W，C8T6 版）
 *
 * @note    【STM32F103C8T6 硬件对应关系（严格遵循 hardware (simplified).md）】
 *          - 电动推杆 1（大臂，D24A #1 - Motor D）：
 *              PWM  : PB1 (TIM3_CH4)
 *              方向 : PA12 (IN1) / PA15* (IN2，已通过 Serial Wire 禁用 JTAG 释放)
 *          - 电动推杆 2（小臂，D24A #2 - Motor A）：
 *              PWM  : PB6 (TIM4_CH1)
 *              方向 : PB3* (IN1) / PB4* (IN2，已通过 Serial Wire 禁用 JTAG 释放)
 *          - 电动推杆 3（挖斗，D24A #2 - Motor B）：
 *              PWM  : PB7 (TIM4_CH2)
 *              方向 : PB5 (IN1) / PB8 (IN2)
 ******************************************************************************
 */

#ifndef __LINEAR_ACTUATOR_H
#define __LINEAR_ACTUATOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    ACTUATOR_1 = 0,   /*!< 电动推杆 1 / 大臂 (PB1, PA12/PA15) */
    ACTUATOR_2 = 1,   /*!< 电动推杆 2 / 小臂 (PB6, PB3/PB4) */
    ACTUATOR_3 = 2,   /*!< 电动推杆 3 / 挖斗 (PB7, PB5/PB8) */
    ACTUATOR_COUNT
} LinearActuatorId_t;

/** 各路推杆软件方向微调宏（实测伸缩方向反了，把对应 0 改为 1 即可） */
#define ACTUATOR1_INVERT_DIR    (0)
#define ACTUATOR2_INVERT_DIR    (0)
#define ACTUATOR3_INVERT_DIR    (0)

void    LinearActuator_Init(void);
void    LinearActuator_SetSpeed(LinearActuatorId_t id, int16_t speed);
void    LinearActuator_Extend(LinearActuatorId_t id, uint16_t speed);
void    LinearActuator_Retract(LinearActuatorId_t id, uint16_t speed);
void    LinearActuator_Stop(LinearActuatorId_t id);
void    LinearActuator_Brake(LinearActuatorId_t id);
void    LinearActuator_StopAll(void);
void    LinearActuator_BrakeAll(void);
int16_t LinearActuator_GetSpeed(LinearActuatorId_t id);

#ifdef __cplusplus
}
#endif

#endif /* __LINEAR_ACTUATOR_H */
