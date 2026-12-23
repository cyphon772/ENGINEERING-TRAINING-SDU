/**
 ******************************************************************************
 * @file    arm_control.c
 * @brief   挖掘机三推杆（大臂/小臂/挖斗）协同挖土与抬起控制实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "arm_control.h"

static ArmState_t s_arm;

static void drive_actuator_with_limit(LinearActuatorId_t id, int16_t signed_spd, uint32_t dt_ms)
{
    uint16_t min_pm = (uint16_t)s_arm.limit_min[id] * 10U;
    uint16_t max_pm = (uint16_t)s_arm.limit_max[id] * 10U;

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

    LinearActuator_SetSpeed(id, signed_spd);

    int32_t delta_pm = ((int32_t)signed_spd * (int32_t)dt_ms) / (int32_t)ARM_FULL_STROKE_MS;
    if (delta_pm == 0 && signed_spd != 0)
    {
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

    s_arm.pos_permille[ACTUATOR_1] = 500U;
    s_arm.pos_permille[ACTUATOR_2] = 500U;
    s_arm.pos_permille[ACTUATOR_3] = 500U;

    LinearActuator_StopAll();
}

void ArmControl_Update(bool lift_pressed, bool dig_pressed, uint32_t dt_ms)
{
    if (lift_pressed && dig_pressed)
    {
        s_arm.mode = ARM_PROG_IDLE;
        LinearActuator_BrakeAll();
        return;
    }

    if (dig_pressed)
    {
        s_arm.mode = ARM_PROG_DIG;
        drive_actuator_with_limit(ACTUATOR_1, (int16_t)(-(int16_t)s_arm.dig_speed[ACTUATOR_1]), dt_ms);
        drive_actuator_with_limit(ACTUATOR_2, (int16_t)(s_arm.dig_speed[ACTUATOR_2]),             dt_ms);
        drive_actuator_with_limit(ACTUATOR_3, (int16_t)(s_arm.dig_speed[ACTUATOR_3]),             dt_ms);
    }
    else if (lift_pressed)
    {
        s_arm.mode = ARM_PROG_LIFT;
        drive_actuator_with_limit(ACTUATOR_1, (int16_t)(s_arm.lift_speed[ACTUATOR_1]),             dt_ms);
        drive_actuator_with_limit(ACTUATOR_2, (int16_t)(-(int16_t)s_arm.lift_speed[ACTUATOR_2]),   dt_ms);
        drive_actuator_with_limit(ACTUATOR_3, (int16_t)(-(int16_t)s_arm.lift_speed[ACTUATOR_3]),   dt_ms);
    }
    else
    {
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
