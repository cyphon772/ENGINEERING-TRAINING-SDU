/**
 ******************************************************************************
 * @file    arm_control.h
 * @brief   挖掘机三推杆（大臂/小臂/挖斗）协同挖土与抬起控制模块（STM32F103C8T6 版）
 *
 * @note    【机械动作与十字键联动逻辑】
 *          - 推杆 1 (ACTUATOR_1，大臂)：伸长 = 大臂上抬，缩短 = 大臂下摆
 *          - 推杆 2 (ACTUATOR_2，小臂)：伸长 = 大小臂内夹角变小，缩短 = 展开
 *          - 推杆 3 (ACTUATOR_3，挖斗)：伸长 = 挖斗挖土，缩短 = 翻斗复位
 *          - 按住 十字键【下】(DOWN) -> 挖土程序：A1 缩短 + A2 伸长 + A3 伸长
 *          - 按住 十字键【上】(UP)   -> 抬起程序：A1 伸长 + A2 缩短 + A3 缩短
 ******************************************************************************
 */

#ifndef __ARM_CONTROL_H
#define __ARM_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "linear_actuator.h"

/* ============================================================================
 * 【★ 挖臂三推杆核心可调参数区 — 调试动作协调性时修改这里 ★】
 * 以下参数均会实时显示在 IIC OLED 小屏幕右侧，并记录在 README_C8T6.md 中！
 * ============================================================================ */

/** 挖土程序（十字键 DOWN）三路推杆速度（PWM 占空比 0 ~ 1000） */
#define ARM_DIG_SPEED_1             (750U)  /*!< 大臂 (A1) 缩短速度 */
#define ARM_DIG_SPEED_2             (850U)  /*!< 小臂 (A2) 伸长速度 */
#define ARM_DIG_SPEED_3             (900U)  /*!< 挖斗 (A3) 伸长速度 */

/** 抬起程序（十字键 UP）三路推杆速度（PWM 占空比 0 ~ 1000） */
#define ARM_LIFT_SPEED_1            (950U)  /*!< 大臂 (A1) 伸长速度 */
#define ARM_LIFT_SPEED_2            (800U)  /*!< 小臂 (A2) 缩短速度 */
#define ARM_LIFT_SPEED_3            (750U)  /*!< 挖斗 (A3) 缩短速度 */

/**
 * @brief 三路推杆软限位百分比（0 ~ 100%）
 *        若希望完全依靠推杆自身内置硬件限位开关，可将 ARM_SOFT_LIMIT_ENABLE 设为 0
 */
#define ARM_SOFT_LIMIT_ENABLE       (1)

#define ARM_LIMIT_MIN_1             (5U)
#define ARM_LIMIT_MAX_1             (95U)
#define ARM_LIMIT_MIN_2             (5U)
#define ARM_LIMIT_MAX_2             (95U)
#define ARM_LIMIT_MIN_3             (5U)
#define ARM_LIMIT_MAX_3             (95U)

/** IP60-12V-75mm-15S-W 满行程估算时间（毫秒） */
#define ARM_FULL_STROKE_MS          (15000U)

typedef enum
{
    ARM_PROG_IDLE = 0,
    ARM_PROG_DIG,
    ARM_PROG_LIFT
} ArmProgramMode_t;

typedef struct
{
    ArmProgramMode_t mode;
    uint16_t         dig_speed[ACTUATOR_COUNT];
    uint16_t         lift_speed[ACTUATOR_COUNT];
    uint8_t          limit_min[ACTUATOR_COUNT];
    uint8_t          limit_max[ACTUATOR_COUNT];
    uint16_t         pos_permille[ACTUATOR_COUNT];
    bool             soft_limit_enabled;
} ArmState_t;

void              ArmControl_Init(void);
void              ArmControl_Update(bool lift_pressed, bool dig_pressed, uint32_t dt_ms);
void              ArmControl_EmergencyStop(void);
const ArmState_t *ArmControl_GetState(void);

#ifdef __cplusplus
}
#endif

#endif /* __ARM_CONTROL_H */
