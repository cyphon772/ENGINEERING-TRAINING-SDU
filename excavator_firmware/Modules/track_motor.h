/**
 ******************************************************************************
 * @file    track_motor.h
 * @brief   挖掘机左右履带减速电机驱动模块（2 × 威恒传动 JGB37-520, 12V 60RPM）
 *
 * @note    【硬件对应关系（严格遵循 hardware.md）】
 *          - 左履带电机（D24A #1 - Motor A）：
 *              PWM    : PA6 (TIM3_CH1)
 *              方向   : PC0 (IN1) / PC1 (IN2)
 *              编码器 : PA0 (E1A), PA1 (E1B) -> TIM2 硬件正交编码器模式
 *          - 右履带电机（D24A #1 - Motor B）：
 *              PWM    : PA7 (TIM3_CH2)
 *              方向   : PC2 (IN1) / PC3 (IN2)
 *              编码器 : PE9 (E2A), PE11 (E2B) -> TIM1 硬件正交编码器模式（完全重映射）
 *
 *          【电机参数参考（威恒传动 JGB37-520 12V 60RPM）】
 *          - 额定电压：12V，额定输出转速：60 RPM（空载约 60~66 RPM）
 *          - 后续做速度闭环 PID 时，可直接调用本模块的编码器读取接口获取实际脉冲增量。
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
 * @brief 左右履带软件方向微调宏
 * @note  履带底盘左右两个电机通常是对称安装的，装车实测时如果发现
 *        给正值却往后退，只需把对应的 0 改为 1 即可，无需拆焊电机线！
 */
#define TRACK_LEFT_INVERT_DIR       (0)
#define TRACK_RIGHT_INVERT_DIR      (0)

/**
 * @brief 编码器计数方向微调宏（1 = 正向计数，-1 = 反向计数）
 *        实测向前推车时，如果编码器读数为负，把对应的 1 改为 -1。
 */
#define TRACK_LEFT_ENCODER_SIGN     (1)
#define TRACK_RIGHT_ENCODER_SIGN    (1)

/**
 * @brief 初始化左右履带电机（启动 PWM 和 TIM1/TIM2 硬件编码器接口）
 */
void TrackMotor_Init(void);

/**
 * @brief 单独设置左履带电机速度
 * @param speed 速度值 [-1000, +1000]，正值前进，负值后退，0 停止
 */
void TrackMotor_SetLeft(int16_t speed);

/**
 * @brief 单独设置右履带电机速度
 * @param speed 速度值 [-1000, +1000]，正值前进，负值后退，0 停止
 */
void TrackMotor_SetRight(int16_t speed);

/**
 * @brief 同时设置左右履带速度（坦克式双摇杆控制）
 * @param left_speed  左履带速度 [-1000, +1000]
 * @param right_speed 右履带速度 [-1000, +1000]
 */
void TrackMotor_SetBoth(int16_t left_speed, int16_t right_speed);

/**
 * @brief 差速混合驱动接口（适合单摇杆“油门 + 转向”控制）
 * @param throttle 前进/后退分量 [-1000, +1000]，正值前进
 * @param turn     左右转向分量 [-1000, +1000]，正值右转，负值左转
 */
void TrackMotor_Drive(int16_t throttle, int16_t turn);

/**
 * @brief 左右履带同时自由滑行停止
 */
void TrackMotor_StopAll(void);

/**
 * @brief 左右履带同时电子刹车（急停）
 */
void TrackMotor_BrakeAll(void);

/**
 * @brief 读取左履带编码器自上次调用以来的脉冲增量（4倍频正交计数）
 * @retval 有符号 16 位脉冲变化量（正值=前进，负值=后退）
 */
int16_t TrackMotor_ReadLeftEncoderDelta(void);

/**
 * @brief 读取右履带编码器自上次调用以来的脉冲增量（4倍频正交计数）
 * @retval 有符号 16 位脉冲变化量（正值=前进，负值=后退）
 */
int16_t TrackMotor_ReadRightEncoderDelta(void);

/**
 * @brief 获取左履带累计总脉冲数（32位，不会像16位计数器那样很快溢出）
 */
int32_t TrackMotor_GetLeftTotalCount(void);

/**
 * @brief 获取右履带累计总脉冲数
 */
int32_t TrackMotor_GetRightTotalCount(void);

/**
 * @brief 清零左右编码器硬件计数器和累计值
 */
void TrackMotor_ResetEncoders(void);

/**
 * @brief 获取当前左右履带设定的速度值
 */
int16_t TrackMotor_GetLeftSpeed(void);
int16_t TrackMotor_GetRightSpeed(void);

#ifdef __cplusplus
}
#endif

#endif /* __TRACK_MOTOR_H */
