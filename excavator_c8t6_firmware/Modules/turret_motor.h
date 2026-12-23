/**
 ******************************************************************************
 * @file    turret_motor.h
 * @brief   挖掘机云台旋转电机驱动模块（12V N20 倒插 + 双齿轮啮合传动，C8T6 版）
 *
 * @note    【STM32F103C8T6 硬件对应关系（严格遵循 hardware (simplified).md）】
 *          - 通道：D24A #1 - Motor C
 *          - PWM ：PB0 (TIM3_CH3)
 *          - 方向：PA10 (IN1) / PA11 (IN2)
 *          - 编码器：无
 *
 *          【机械传动方向约定（俯视视角）】
 *          规定云台从上往下俯视时【顺时针为正方向】：
 *          - 右摇杆向右摆 (rx > 0) -> 传入正值 -> 云台顺时针转（倒插 N20 电机自动逆时针转）
 *          - 右摇杆向左摆 (rx < 0) -> 传入负值 -> 云台逆时针转（倒插 N20 电机自动顺时针转）
 ******************************************************************************
 */

#ifndef __TURRET_MOTOR_H
#define __TURRET_MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** 双齿轮传动方向反转补偿（默认 1；若实测方向相反，改为 0 即可无需改线） */
#define TURRET_GEAR_INVERT          (1)

void    TurretMotor_Init(void);
void    TurretMotor_SetSpeed(int16_t turret_speed);
void    TurretMotor_RotateCW(uint16_t speed);
void    TurretMotor_RotateCCW(uint16_t speed);
void    TurretMotor_Stop(void);
void    TurretMotor_Brake(void);
int16_t TurretMotor_GetSpeed(void);

#ifdef __cplusplus
}
#endif

#endif /* __TURRET_MOTOR_H */
