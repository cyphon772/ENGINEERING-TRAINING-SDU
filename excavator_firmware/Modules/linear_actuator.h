/**
 ******************************************************************************
 * @file    linear_actuator.h
 * @brief   挖掘机 3 路电动丝杆（推杆）独立驱动模块（IP60-12V-75mm-15S-W）
 *
 * @note    【硬件对应关系（严格遵循 hardware.md）】
 *          - 电动丝杆 1（D24A #1 - Motor D, U11）：
 *              PWM  : PB1 (TIM3_CH4)
 *              方向 : PC6 (IN1) / PC7 (IN2)
 *          - 电动丝杆 2（D24A #2 - Motor A, U12）：
 *              PWM  : PB6 (TIM4_CH1)
 *              方向 : PE0 (IN1) / PE1 (IN2)
 *          - 电动丝杆 3（D24A #2 - Motor B, U12）：
 *              PWM  : PB7 (TIM4_CH2)
 *              方向 : PE2 (IN1) / PE3 (IN2)
 *
 *          【硬件特性说明】
 *          IP60-12V-75mm-15S-W 为两线直流有刷电动推杆，自带两端内置限位开关：
 *          伸出到顶或缩回到底时，内部限位开关会自动断电保护电机，不会烧毁；
 *          但反向通电后仍可正常反向运动。
 *
 *          【当前设计范围】
 *          本模块目前只提供 3 根丝杆各自的“独立可控接口”（伸出/缩回/停止/刹车），
 *          暂不包含三丝杆联动或挖掘机臂逆运动学配合逻辑，方便后续按需扩展。
 ******************************************************************************
 */

#ifndef __LINEAR_ACTUATOR_H
#define __LINEAR_ACTUATOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief 3 路电动丝杆编号枚举
 */
typedef enum
{
    ACTUATOR_1 = 0,   /*!< 电动丝杆 1 (PB1, PC6/PC7) */
    ACTUATOR_2 = 1,   /*!< 电动丝杆 2 (PB6, PE0/PE1) */
    ACTUATOR_3 = 2,   /*!< 电动丝杆 3 (PB7, PE2/PE3) */
    ACTUATOR_COUNT    /*!< 丝杆总数（用于边界检查） */
} LinearActuatorId_t;

/**
 * @brief 各路丝杆软件方向微调宏
 * @note  如果某根丝杆调用 Extend() 时实际是缩回，把对应宏从 0 改为 1 即可。
 */
#define ACTUATOR1_INVERT_DIR    (0)
#define ACTUATOR2_INVERT_DIR    (0)
#define ACTUATOR3_INVERT_DIR    (0)

/**
 * @brief 初始化全部 3 路电动丝杆（启动 PWM 并默认停止）
 */
void LinearActuator_Init(void);

/**
 * @brief 设置指定丝杆的运动速度与方向
 * @param id    丝杆编号（ACTUATOR_1 / ACTUATOR_2 / ACTUATOR_3）
 * @param speed 速度值 [-1000, +1000]
 *              > 0 : 伸出 (Extend)
 *              < 0 : 缩回 (Retract)
 *              = 0 : 停止
 */
void LinearActuator_SetSpeed(LinearActuatorId_t id, int16_t speed);

/**
 * @brief 控制指定丝杆伸出
 * @param id    丝杆编号
 * @param speed 伸出速度 [0, 1000]（推杆一般建议 600~1000，低占空比可能推力不足）
 */
void LinearActuator_Extend(LinearActuatorId_t id, uint16_t speed);

/**
 * @brief 控制指定丝杆缩回
 * @param id    丝杆编号
 * @param speed 缩回速度 [0, 1000]
 */
void LinearActuator_Retract(LinearActuatorId_t id, uint16_t speed);

/**
 * @brief 停止指定丝杆（自由停止）
 */
void LinearActuator_Stop(LinearActuatorId_t id);

/**
 * @brief 指定丝杆电子刹车（急停）
 */
void LinearActuator_Brake(LinearActuatorId_t id);

/**
 * @brief 全部 3 路丝杆同时停止
 */
void LinearActuator_StopAll(void);

/**
 * @brief 全部 3 路丝杆同时电子刹车
 */
void LinearActuator_BrakeAll(void);

/**
 * @brief 查询指定丝杆当前设定速度
 */
int16_t LinearActuator_GetSpeed(LinearActuatorId_t id);

#ifdef __cplusplus
}
#endif

#endif /* __LINEAR_ACTUATOR_H */
