/**
 ******************************************************************************
 * @file    turret_motor.h
 * @brief   挖掘机云台旋转电机驱动模块（12V N20 减速电机 + 双齿轮啮合传动）
 *
 * @note    【硬件对应关系（严格遵循 hardware.md）】
 *          - 通道：D24A #1 - Motor C (U11)
 *          - PWM ：PB0 (TIM3_CH3)
 *          - 方向：PC4 (IN1) / PC5 (IN2)
 *          - 编码器：无
 *
 *          【机械传动方向说明（重要！）】
 *          N20 电机通过“两个外啮合齿轮”带动云台旋转：
 *            - 电机顺时针转 -> 云台逆时针转
 *            - 电机逆时针转 -> 云台顺时针转
 *          因此本模块内部默认启用 `TURRET_GEAR_INVERT = 1`，
 *          对外提供的接口全部以【云台自身视角】为准：
 *            - `TurretMotor_SetSpeed(+500)` 或 `TurretMotor_RotateCW(500)` -> 云台顺时针转
 *            - `TurretMotor_SetSpeed(-500)` 或 `TurretMotor_RotateCCW(500)` -> 云台逆时针转
 *          上层遥控器/蓝牙代码完全不需要关心齿轮反向的细节！
 ******************************************************************************
 */

#ifndef __TURRET_MOTOR_H
#define __TURRET_MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief 双齿轮传动方向反转补偿（1 = 电机方向与云台方向相反，默认开启）
 * @note  如果实际接线上已经把电机两根线反接了，且实测方向反了，把这里改为 0 即可。
 */
#define TURRET_GEAR_INVERT          (1)

/**
 * @brief 初始化云台 N20 电机（启动 TIM3_CH3 PWM 并默认停止）
 */
void TurretMotor_Init(void);

/**
 * @brief 以【云台视角】设置旋转速度与方向
 * @param turret_speed 目标速度 [-1000, +1000]
 *                     > 0 : 云台顺时针旋转 (CW)  [内部自动控制电机逆时针转]
 *                     < 0 : 云台逆时针旋转 (CCW) [内部自动控制电机顺时针转]
 *                     = 0 : 停止旋转
 */
void TurretMotor_SetSpeed(int16_t turret_speed);

/**
 * @brief 控制云台顺时针旋转（俯视角度）
 * @param speed 转速大小 [0, 1000]
 */
void TurretMotor_RotateCW(uint16_t speed);

/**
 * @brief 控制云台逆时针旋转（俯视角度）
 * @param speed 转速大小 [0, 1000]
 */
void TurretMotor_RotateCCW(uint16_t speed);

/**
 * @brief 云台自由滑行停止
 */
void TurretMotor_Stop(void);

/**
 * @brief 云台电子刹车（急停，减少惯性偏移）
 */
void TurretMotor_Brake(void);

/**
 * @brief 获取当前云台逻辑速度（[-1000, +1000]，以云台视角为准）
 */
int16_t TurretMotor_GetSpeed(void);

#ifdef __cplusplus
}
#endif

#endif /* __TURRET_MOTOR_H */
