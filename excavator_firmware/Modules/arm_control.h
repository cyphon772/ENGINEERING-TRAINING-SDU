/**
 ******************************************************************************
 * @file    arm_control.h
 * @brief   挖掘机三推杆（大臂/小臂/挖斗）协同挖土与抬起控制模块
 *
 * @note    【机械结构与动作方向对应关系】
 *          - 推杆 1 (ACTUATOR_1，大臂 Boom)：伸长 = 大臂上抬，缩短 = 大臂下摆
 *          - 推杆 2 (ACTUATOR_2，小臂 Stick)：伸长 = 大小臂内夹角变小（收臂），缩短 = 展开
 *          - 推杆 3 (ACTUATOR_3，挖斗 Bucket)：伸长 = 挖斗挖土（收斗），缩短 = 翻斗复位
 *
 *          【手柄十字键联动程序】
 *          - 按住 十字键【下】(DOWN) -> 挖土程序 (ARM_PROG_DIG)：
 *              推杆 1 缩短（大臂下摆） + 推杆 2 伸长（小臂收拢） + 推杆 3 伸长（挖斗挖土）
 *          - 按住 十字键【上】(UP)   -> 挖土后抬起程序 (ARM_PROG_LIFT)：
 *              推杆 1 伸长（大臂上抬） + 推杆 2 缩短（小臂展开） + 推杆 3 缩短（挖斗复位）
 *          - 松开按键 -> 三根推杆立即电子刹车悬停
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
 * 这些参数同时会实时显示在 IIC OLED 小屏幕上，并记录在项目根目录的 README.md 中！
 * ============================================================================ */

/**
 * @brief 挖土程序（十字键 DOWN）三路推杆既定速度（PWM 占空比 0 ~ 1000）
 *        说明：大臂下摆略慢(750)防砸地，小臂收拢适中(850)，挖斗给足推力(900)切入土中
 */
#define ARM_DIG_SPEED_1             (750U)  /*!< 大臂 (A1) 缩短速度 */
#define ARM_DIG_SPEED_2             (850U)  /*!< 小臂 (A2) 伸长速度 */
#define ARM_DIG_SPEED_3             (900U)  /*!< 挖斗 (A3) 伸长速度 */

/**
 * @brief 抬起程序（十字键 UP）三路推杆既定速度（PWM 占空比 0 ~ 1000）
 *        说明：满斗抬升大臂负载最大，给足推力(950)；小臂与挖斗配合展开(800 / 750)
 */
#define ARM_LIFT_SPEED_1            (950U)  /*!< 大臂 (A1) 伸长速度 */
#define ARM_LIFT_SPEED_2            (800U)  /*!< 小臂 (A2) 缩短速度 */
#define ARM_LIFT_SPEED_3            (750U)  /*!< 挖斗 (A3) 缩短速度 */

/**
 * @brief 三路推杆软限位百分比（0 ~ 100%，0%=完全缩回，100%=完全伸出）
 *        说明：IP60-12V-75mm-15S-W 本身已有硬件两端限位开关。
 *        这里的软限位基于运行时间估算行程（每满行程约 15 秒），用于防止机械结构干涉；
 *        若实测希望完全依赖硬件内置限位开关，只需将 min 设为 0、max 设为 100 或关闭软限位宏！
 */
#define ARM_SOFT_LIMIT_ENABLE       (1)     /*!< 1=启用软件行程限位，0=仅使用推杆内置硬件限位 */

#define ARM_LIMIT_MIN_1             (5U)    /*!< 大臂 (A1) 最小缩回软限位 (%) */
#define ARM_LIMIT_MAX_1             (95U)   /*!< 大臂 (A1) 最大伸出软限位 (%) */

#define ARM_LIMIT_MIN_2             (5U)    /*!< 小臂 (A2) 最小缩回软限位 (%) */
#define ARM_LIMIT_MAX_2             (95U)   /*!< 小臂 (A2) 最大伸出软限位 (%) */

#define ARM_LIMIT_MIN_3             (5U)    /*!< 挖斗 (A3) 最小缩回软限位 (%) */
#define ARM_LIMIT_MAX_3             (95U)   /*!< 挖斗 (A3) 最大伸出软限位 (%) */

/** IP60-12V-75mm-15S-W 满行程估算时间（毫秒，型号中 15S 表示约 15 秒全行程） */
#define ARM_FULL_STROKE_MS          (15000U)

/**
 * @brief 挖臂程序当前运行模式
 */
typedef enum
{
    ARM_PROG_IDLE = 0,  /*!< 静止待命 */
    ARM_PROG_DIG,       /*!< 挖土程序运行中（十字键下） */
    ARM_PROG_LIFT       /*!< 抬起程序运行中（十字键上） */
} ArmProgramMode_t;

/**
 * @brief 挖臂参数与实时状态结构体（供 OLED 显示与外部调试读取）
 */
typedef struct
{
    ArmProgramMode_t mode;                          /*!< 当前程序模式 */
    uint16_t         dig_speed[ACTUATOR_COUNT];     /*!< 挖土设定速度 (0~1000) */
    uint16_t         lift_speed[ACTUATOR_COUNT];    /*!< 抬起设定速度 (0~1000) */
    uint8_t          limit_min[ACTUATOR_COUNT];     /*!< 软限位下限 (0~100%) */
    uint8_t          limit_max[ACTUATOR_COUNT];     /*!< 软限位上限 (0~100%) */
    uint16_t         pos_permille[ACTUATOR_COUNT];  /*!< 估算行程千分比 (0~1000 -> 0.0~100.0%) */
    bool             soft_limit_enabled;            /*!< 是否启用软限位 */
} ArmState_t;

/**
 * @brief 初始化挖臂联动控制模块（载入默认参数，三推杆默认停机）
 */
void ArmControl_Init(void);

/**
 * @brief 挖臂联动周期更新函数（需每 20ms 调用一次）
 * @param lift_pressed true=十字键【上】按住（执行抬起程序）
 * @param dig_pressed  true=十字键【下】按住（执行挖土程序）
 * @param dt_ms        距上次调用的时间间隔（通常为 20ms）
 */
void ArmControl_Update(bool lift_pressed, bool dig_pressed, uint32_t dt_ms);

/**
 * @brief 紧急停止三根推杆（安全急停/信号丢失时调用）
 */
void ArmControl_EmergencyStop(void);

/**
 * @brief 获取挖臂当前状态与参数结构体指针（供 OLED 屏幕显示）
 */
const ArmState_t *ArmControl_GetState(void);

#ifdef __cplusplus
}
#endif

#endif /* __ARM_CONTROL_H */
