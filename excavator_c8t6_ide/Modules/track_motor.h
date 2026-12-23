/**
 ******************************************************************************
 * @file    track_motor.h
 * @brief   挖掘机左右履带减速电机驱动模块（2 × 威恒传动 JGB37-520, 12V 60RPM）
 *
 * @note    【STM32F103C8T6 硬件对应关系（严格遵循 hardware (simplified).md）】
 *          - 左履带电机（D24A #1 - Motor A）：
 *              PWM    : PA6 (TIM3_CH1)
 *              方向   : PA2 (IN1) / PA3 (IN2)
 *              编码器 : PA0 (E1A), PA1 (E1B) -> TIM2 硬件正交编码器模式
 *          - 右履带电机（D24A #1 - Motor B）：
 *              PWM    : PA7 (TIM3_CH2)
 *              方向   : PA4 (IN1) / PA5 (IN2)
 *              编码器 : PA8 (E2A), PA9 (E2B) -> TIM1 硬件正交编码器模式
 ******************************************************************************
 */

#ifndef __TRACK_MOTOR_H
#define __TRACK_MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 左右履带软件方向微调宏（装车实测若某侧反转，把对应 0 改为 1 即可）
 */
#define TRACK_LEFT_INVERT_DIR       (0)
#define TRACK_RIGHT_INVERT_DIR      (0)

/** 编码器计数方向微调宏（1=正向，-1=反向） */
#define TRACK_LEFT_ENCODER_SIGN     (1)
#define TRACK_RIGHT_ENCODER_SIGN    (1)

void    TrackMotor_Init(void);
void    TrackMotor_SetLeft(int16_t speed);
void    TrackMotor_SetRight(int16_t speed);
void    TrackMotor_SetBoth(int16_t left_speed, int16_t right_speed);
void    TrackMotor_Drive(int16_t throttle, int16_t turn);
void    TrackMotor_StopAll(void);
void    TrackMotor_BrakeAll(void);

int16_t TrackMotor_ReadLeftEncoderDelta(void);
int16_t TrackMotor_ReadRightEncoderDelta(void);
int32_t TrackMotor_GetLeftTotalCount(void);
int32_t TrackMotor_GetRightTotalCount(void);
void    TrackMotor_ResetEncoders(void);

int16_t TrackMotor_GetLeftSpeed(void);
int16_t TrackMotor_GetRightSpeed(void);

#ifdef __cplusplus
}
#endif

#endif /* __TRACK_MOTOR_H */
