/**
 ******************************************************************************
 * @file    chassis_control.h
 * @brief   挖掘机底盘 F1 风格九档加速度与线性差速转向控制模块
 *
 * @note    【操作逻辑说明（仿《F1 25》体验）】
 *          1. 九个加速度挡位（从低到高）：
 *               -4, -3, -2, -1, P (0), +1, +2, +3, +4
 *             - 正数挡位（1~4）：前进，数字越大【加速度力度】越猛
 *             - 负数挡位（-1~-4）：后退，绝对值越大【加速度力度】越猛
 *             - P 挡（0）：驻车挡（默认挡位），油门无效，但允许左摇杆原地自转
 *             - 按手柄 方块键 (Square) 升挡，按 叉号键 (Cross/X) 降挡
 *
 *          2. 非线性扳机油门/刹车：
 *             - 按住 RT 键：按当前挡位的加速度梯度逐步加速（上限 CHASSIS_MAX_SPEED）
 *             - 按住 LT 键：强力刹车减速至 0
 *             - 松开 RT/LT：自然滑行减速至 0
 *
 *          3. 左摇杆 X 轴线性差速转向：
 *             - P 挡时：摇杆向左 -> 左履带负转、右履带正转（绝对值相等，原地左转）；
 *                       摇杆向右 -> 左履带正转、右履带负转（绝对值相等，原地右转）。
 *             - 非 P 挡时：摇杆 X 轴偏移量决定速度差 Δv，采用【内侧履带 = 原速 - Δv】，
 *                       且内侧履带转速最低钳位为 0（绝不反转），实现行进间顺滑转弯！
 ******************************************************************************
 */

#ifndef __CHASSIS_CONTROL_H
#define __CHASSIS_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * 【★ 加速度梯度与转向参数区 — 调试手感时改这里即可 ★】
 * 对应控制周期：20ms（50Hz），速度范围：0 ~ 1000（对应 PWM 占空比 0% ~ 100%）
 * ============================================================================ */

/** 9 档范围定义 */
#define CHASSIS_GEAR_MIN            (-4)
#define CHASSIS_GEAR_PARK           (0)
#define CHASSIS_GEAR_MAX            (4)

/** 最高行驶 PWM 速度上限（0 ~ 1000） */
#define CHASSIS_MAX_SPEED           (1000)

/**
 * @brief 各挡位【加速度力度梯度】（单位：每 20ms 周期增加的 PWM 值）
 *        估算从 0 加速到满速 (1000) 所需时间：
 *          - 1 档 / -1 档 (step =  5) : 约 4.0 秒（极柔和起步，精细微调）
 *          - 2 档 / -2 档 (step = 10) : 约 2.0 秒（标准巡航）
 *          - 3 档 / -3 档 (step = 18) : 约 1.1 秒（运动模式，响应利落）
 *          - 4 档 / -4 档 (step = 30) : 约 0.67 秒（F1 弹射起步！）
 */
#define CHASSIS_ACCEL_STEP_G1       (5)
#define CHASSIS_ACCEL_STEP_G2       (10)
#define CHASSIS_ACCEL_STEP_G3       (18)
#define CHASSIS_ACCEL_STEP_G4       (30)

/** 刹车减速度（按住 LT 时每 20ms 减少的 PWM 值，约 0.55 秒刹停） */
#define CHASSIS_BRAKE_DECEL_STEP    (36)

/** 松开油门后的自然滑行减速度（每 20ms 减少的 PWM 值，约 1.6 秒滑停） */
#define CHASSIS_COAST_DECEL_STEP    (12)

/** P 挡下左摇杆满偏时的原地自转最大速度（0 ~ 1000） */
#define CHASSIS_PIVOT_MAX_SPEED     (700)

/** 非 P 挡下左摇杆满偏时的最大单侧降速差值 Δv（0 ~ 1000） */
#define CHASSIS_STEER_DIFF_MAX      (1000)

/**
 * @brief 底盘控制状态结构体（供 OLED 仪表盘与调试查询）
 */
typedef struct
{
    int8_t  gear;               /*!< 当前挡位：-4 ~ +4，0 表示 P 挡 */
    int16_t base_speed_mag;     /*!< 当前行驶基础速度大小 [0, 1000] */
    int16_t left_out;           /*!< 最终输出给左履带的 PWM 速度 [-1000, +1000] */
    int16_t right_out;          /*!< 最终输出给右履带的 PWM 速度 [-1000, +1000] */
    bool    braking;            /*!< 当前是否正在踩刹车 (LT) */
    bool    accelerating;       /*!< 当前是否正在踩油门 (RT) */
} ChassisState_t;

/**
 * @brief 初始化底盘控制模块（默认进入 P 挡，速度归零）
 */
void Chassis_Init(void);

/**
 * @brief 升挡（方块键单次触发：-4 -> ... -> P -> 1 -> ... -> 4）
 */
void Chassis_ShiftUp(void);

/**
 * @brief 降挡（叉号键单次触发：4 -> ... -> P -> -1 -> ... -> -4）
 */
void Chassis_ShiftDown(void);

/**
 * @brief 强制切入 P 挡并立即停机（用于开机默认状态或信号恢复安全复位）
 */
void Chassis_ForcePark(void);

/**
 * @brief 底盘周期更新函数（需每 20ms 调用一次）
 * @param rt_pressed true=油门(RT)按下
 * @param lt_pressed true=刹车(LT)按下
 * @param lx_input   左摇杆 X 轴分量 [-1000, +1000]（负=左转，正=右转）
 */
void Chassis_Update(bool rt_pressed, bool lt_pressed, int16_t lx_input);

/**
 * @brief 紧急停机（信号丢失或安全急停时调用，立刻切断履带输出）
 */
void Chassis_EmergencyStop(void);

/**
 * @brief 获取当前底盘运行状态只读指针（供 OLED 画面显示）
 */
const ChassisState_t *Chassis_GetState(void);

/**
 * @brief 获取当前挡位对应的加速度步进值（供调试显示）
 */
int16_t Chassis_GetCurrentAccelStep(void);

/**
 * @brief 将挡位整数转换为显示字符串（如 "P", "1", "-4"）
 */
const char *Chassis_GearToString(int8_t gear);

#ifdef __cplusplus
}
#endif

#endif /* __CHASSIS_CONTROL_H */
