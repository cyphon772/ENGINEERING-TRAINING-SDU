/**
 ******************************************************************************
 * @file    arm_control.c
 * @brief   挖掘机三推杆（大臂/小臂/挖斗）协同挖土与抬起控制实现
 ******************************************************************************
 */

#include "arm_control.h"

static ArmState_t s_arm;

/**
 * @brief 驱动单根推杆并更新基于时间的估算行程（同时检查软限位）
 * @param id         推杆编号
 * @param signed_spd 正值=伸出，负值=缩回，0=停止
 * @param dt_ms      控制周期（ms）
 */
static void drive_actuator_with_limit(LinearActuatorId_t id, int16_t signed_spd, uint32_t dt_ms)
{
    uint16_t min_pm = (uint16_t)s_arm.limit_min[id] * 10U;
    uint16_t max_pm = (uint16_t)s_arm.limit_max[id] * 10U;

    /* 1. 检查软限位：到达极限位置时自动停止该推杆 */
    if (s_arm.soft_limit_enabled)
    {
        if (signed_spd > 0 && s_arm.pos_permille[id] >= max_pm)
        {
            LinearActuator_Brake(id);
            return;
        }
        if (signed_spd < 0 && s_arm.pos_permille[id] <= min_pm)
        {
            LinearActuator_Brake(id);
            return;
        }
    }

    /* 2. 下发速度给底层独立推杆模块 */
    LinearActuator_SetSpeed(id, signed_spd);

    /* 3. 根据速度比例与时间 dt_ms 估算行程变化量（单位：千分比 0~1000） */
    int32_t delta_pm = ((int32_t)signed_spd * (int32_t)dt_ms) / (int32_t)ARM_FULL_STROKE_MS;
    if (delta_pm == 0 && signed_spd != 0)
    {
        /* 防止极小周期整除为 0，确保行程估算单调更新 */
        delta_pm = (signed_spd > 0) ? 1 : -1;
    }

    int32_t next_pos = (int32_t)s_arm.pos_permille[id] + delta_pm;
    if (next_pos < 0)    next_pos = 0;
    if (next_pos > 1000) next_pos = 1000;
    s_arm.pos_permille[id] = (uint16_t)next_pos;
}

void ArmControl_Init(void)
{
    s_arm.mode = ARM_PROG_IDLE;
    s_arm.soft_limit_enabled = (ARM_SOFT_LIMIT_ENABLE != 0);

    s_arm.dig_speed[ACTUATOR_1]  = ARM_DIG_SPEED_1;
    s_arm.dig_speed[ACTUATOR_2]  = ARM_DIG_SPEED_2;
    s_arm.dig_speed[ACTUATOR_3]  = ARM_DIG_SPEED_3;

    s_arm.lift_speed[ACTUATOR_1] = ARM_LIFT_SPEED_1;
    s_arm.lift_speed[ACTUATOR_2] = ARM_LIFT_SPEED_2;
    s_arm.lift_speed[ACTUATOR_3] = ARM_LIFT_SPEED_3;

    s_arm.limit_min[ACTUATOR_1]  = ARM_LIMIT_MIN_1;
    s_arm.limit_max[ACTUATOR_1]  = ARM_LIMIT_MAX_1;
    s_arm.limit_min[ACTUATOR_2]  = ARM_LIMIT_MIN_2;
    s_arm.limit_max[ACTUATOR_2]  = ARM_LIMIT_MAX_2;
    s_arm.limit_min[ACTUATOR_3]  = ARM_LIMIT_MIN_3;
    s_arm.limit_max[ACTUATOR_3]  = ARM_LIMIT_MAX_3;

    /* 上电初始默认估算在中位 50% (500‰)，方便两个方向都能立即测试 */
    s_arm.pos_permille[ACTUATOR_1] = 500U;
    s_arm.pos_permille[ACTUATOR_2] = 500U;
    s_arm.pos_permille[ACTUATOR_3] = 500U;

    LinearActuator_StopAll();
}

void ArmControl_Update(bool lift_pressed, bool dig_pressed, uint32_t dt_ms)
{
    /* 同时按上下键视为误操作，安全停机 */
    if (lift_pressed && dig_pressed)
    {
        s_arm.mode = ARM_PROG_IDLE;
        LinearActuator_BrakeAll();
        return;
    }

    if (dig_pressed)
    {
        /*
         * 挖土程序（十字键 DOWN）：
         *   推杆 1 (大臂)：缩短 (-)
         *   推杆 2 (小臂)：伸长 (+)
         *   推杆 3 (挖斗)：伸长 (+)
         */
        s_arm.mode = ARM_PROG_DIG;
        drive_actuator_with_limit(ACTUATOR_1, (int16_t)(-(int16_t)s_arm.dig_speed[ACTUATOR_1]), dt_ms);
        drive_actuator_with_limit(ACTUATOR_2, (int16_t)(s_arm.dig_speed[ACTUATOR_2]),             dt_ms);
        drive_actuator_with_limit(ACTUATOR_3, (int16_t)(s_arm.dig_speed[ACTUATOR_3]),             dt_ms);
    }
    else if (lift_pressed)
    {
        /*
         * 挖土后抬起程序（十字键 UP）：三个推杆各自做相反运动
         *   推杆 1 (大臂)：伸长 (+)
         *   推杆 2 (小臂)：缩短 (-)
         *   推杆 3 (挖斗)：缩短 (-)
         */
        s_arm.mode = ARM_PROG_LIFT;
        drive_actuator_with_limit(ACTUATOR_1, (int16_t)(s_arm.lift_speed[ACTUATOR_1]),             dt_ms);
        drive_actuator_with_limit(ACTUATOR_2, (int16_t)(-(int16_t)s_arm.lift_speed[ACTUATOR_2]),   dt_ms);
        drive_actuator_with_limit(ACTUATOR_3, (int16_t)(-(int16_t)s_arm.lift_speed[ACTUATOR_3]),   dt_ms);
    }
    else
    {
        /* 仅在刚松开按键时触发停止，避免覆盖串口/蓝牙的独立单推杆调试指令 */
        if (s_arm.mode != ARM_PROG_IDLE)
        {
            s_arm.mode = ARM_PROG_IDLE;
            LinearActuator_BrakeAll();
        }
    }
}

void ArmControl_EmergencyStop(void)
{
    s_arm.mode = ARM_PROG_IDLE;
    LinearActuator_StopAll();
}

const ArmState_t *ArmControl_GetState(void)
{
    return &s_arm;
}
