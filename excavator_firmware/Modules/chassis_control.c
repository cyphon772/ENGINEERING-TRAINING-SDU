/**
 ******************************************************************************
 * @file    chassis_control.c
 * @brief   挖掘机底盘 F1 风格九档加速度与线性差速转向控制实现
 ******************************************************************************
 */

#include "chassis_control.h"
#include "track_motor.h"

/* 加速度梯度查找表（索引 0~4 对应 P 挡及 1~4 挡的绝对值） */
static const int16_t s_accel_table[5] = {
    0,                          /* P 挡：加速度为 0 */
    CHASSIS_ACCEL_STEP_G1,      /* ±1 挡 */
    CHASSIS_ACCEL_STEP_G2,      /* ±2 挡 */
    CHASSIS_ACCEL_STEP_G3,      /* ±3 挡 */
    CHASSIS_ACCEL_STEP_G4       /* ±4 挡 */
};

static ChassisState_t s_chassis;

static int8_t abs_gear(int8_t gear)
{
    return (gear < 0) ? (int8_t)(-gear) : gear;
}

void Chassis_Init(void)
{
    s_chassis.gear           = CHASSIS_GEAR_PARK;
    s_chassis.base_speed_mag = 0;
    s_chassis.left_out       = 0;
    s_chassis.right_out      = 0;
    s_chassis.braking        = false;
    s_chassis.accelerating   = false;
    TrackMotor_StopAll();
}

void Chassis_ShiftUp(void)
{
    if (s_chassis.gear < CHASSIS_GEAR_MAX)
    {
        int8_t prev = s_chassis.gear;
        s_chassis.gear++;

        /* 换入 P 挡或跨方向换挡时，将基础速度归零保护齿轮箱 */
        if (s_chassis.gear == CHASSIS_GEAR_PARK || (prev < 0 && s_chassis.gear > 0))
        {
            s_chassis.base_speed_mag = 0;
        }
    }
}

void Chassis_ShiftDown(void)
{
    if (s_chassis.gear > CHASSIS_GEAR_MIN)
    {
        int8_t prev = s_chassis.gear;
        s_chassis.gear--;

        /* 换入 P 挡或跨方向换挡时，将基础速度归零保护齿轮箱 */
        if (s_chassis.gear == CHASSIS_GEAR_PARK || (prev > 0 && s_chassis.gear < 0))
        {
            s_chassis.base_speed_mag = 0;
        }
    }
}

void Chassis_ForcePark(void)
{
    s_chassis.gear           = CHASSIS_GEAR_PARK;
    s_chassis.base_speed_mag = 0;
    s_chassis.left_out       = 0;
    s_chassis.right_out      = 0;
    s_chassis.braking        = false;
    s_chassis.accelerating   = false;
    TrackMotor_StopAll();
}

void Chassis_Update(bool rt_pressed, bool lt_pressed, int16_t lx_input)
{
    /* 限幅左摇杆输入 */
    if (lx_input > 1000)  lx_input = 1000;
    if (lx_input < -1000) lx_input = -1000;

    s_chassis.braking      = lt_pressed;
    s_chassis.accelerating = rt_pressed && (!lt_pressed) && (s_chassis.gear != CHASSIS_GEAR_PARK);

    /* ======================== 情况 1：P 挡（驻车 / 原地自转） ======================== */
    if (s_chassis.gear == CHASSIS_GEAR_PARK)
    {
        s_chassis.base_speed_mag = 0;

        /* P 挡下如果踩刹车 LT，则电子抱死驻车 */
        if (lt_pressed)
        {
            s_chassis.left_out  = 0;
            s_chassis.right_out = 0;
            TrackMotor_BrakeAll();
            return;
        }

        /*
         * P 挡原地转向规则：
         *   - 摇杆向左 (lx_input < 0)：左履带负转、右履带正转，绝对值相等 -> 原地左转
         *   - 摇杆向右 (lx_input > 0)：左履带正转、右履带负转，绝对值相等 -> 原地右转
         */
        int16_t pivot_spd = (int16_t)(((int32_t)lx_input * CHASSIS_PIVOT_MAX_SPEED) / 1000);
        s_chassis.left_out  = pivot_spd;
        s_chassis.right_out = (int16_t)(-pivot_spd);

        if (pivot_spd == 0)
        {
            TrackMotor_StopAll();
        }
        else
        {
            TrackMotor_SetBoth(s_chassis.left_out, s_chassis.right_out);
        }
        return;
    }

    /* ======================== 情况 2：非 P 挡（前进 1~4 / 后退 -1~-4） ======================== */
    /* 1. 计算基础速度大小 base_speed_mag（范围 0 ~ CHASSIS_MAX_SPEED） */
    if (lt_pressed)
    {
        /* 刹车优先于油门 */
        s_chassis.base_speed_mag = (int16_t)(s_chassis.base_speed_mag - CHASSIS_BRAKE_DECEL_STEP);
        if (s_chassis.base_speed_mag < 0)
        {
            s_chassis.base_speed_mag = 0;
        }
    }
    else if (rt_pressed)
    {
        /* 按当前挡位的加速度梯度逐步加速 */
        int16_t accel = s_accel_table[abs_gear(s_chassis.gear)];
        s_chassis.base_speed_mag = (int16_t)(s_chassis.base_speed_mag + accel);
        if (s_chassis.base_speed_mag > CHASSIS_MAX_SPEED)
        {
            s_chassis.base_speed_mag = CHASSIS_MAX_SPEED;
        }
    }
    else
    {
        /* 松开油门和刹车：自然滑行减速 */
        s_chassis.base_speed_mag = (int16_t)(s_chassis.base_speed_mag - CHASSIS_COAST_DECEL_STEP);
        if (s_chassis.base_speed_mag < 0)
        {
            s_chassis.base_speed_mag = 0;
        }
    }

    /* 2. 计算行进间差速转向（原速减去速度差，内侧履带最低为 0，绝不反转！） */
    int16_t left_mag  = s_chassis.base_speed_mag;
    int16_t right_mag = s_chassis.base_speed_mag;

    if (lx_input < 0)
    {
        /* 向左转：左履带为内侧轮，减去速度差，最低钳位为 0 */
        int16_t diff = (int16_t)(((int32_t)(-lx_input) * CHASSIS_STEER_DIFF_MAX) / 1000);
        left_mag = (int16_t)(left_mag - diff);
        if (left_mag < 0)
        {
            left_mag = 0;
        }
    }
    else if (lx_input > 0)
    {
        /* 向右转：右履带为内侧轮，减去速度差，最低钳位为 0 */
        int16_t diff = (int16_t)(((int32_t)lx_input * CHASSIS_STEER_DIFF_MAX) / 1000);
        right_mag = (int16_t)(right_mag - diff);
        if (right_mag < 0)
        {
            right_mag = 0;
        }
    }

    /* 3. 叠加前进/后退挡位符号，输出到左右履带电机 */
    int8_t dir = (s_chassis.gear > 0) ? 1 : -1;
    s_chassis.left_out  = (int16_t)(dir * left_mag);
    s_chassis.right_out = (int16_t)(dir * right_mag);

    if (s_chassis.base_speed_mag == 0 && lt_pressed)
    {
        TrackMotor_BrakeAll();
    }
    else
    {
        TrackMotor_SetBoth(s_chassis.left_out, s_chassis.right_out);
    }
}

void Chassis_EmergencyStop(void)
{
    s_chassis.base_speed_mag = 0;
    s_chassis.left_out       = 0;
    s_chassis.right_out      = 0;
    s_chassis.braking        = false;
    s_chassis.accelerating   = false;
    TrackMotor_StopAll();
}

const ChassisState_t *Chassis_GetState(void)
{
    return &s_chassis;
}

int16_t Chassis_GetCurrentAccelStep(void)
{
    return s_accel_table[abs_gear(s_chassis.gear)];
}

const char *Chassis_GearToString(int8_t gear)
{
    switch (gear)
    {
    case -4: return "-4";
    case -3: return "-3";
    case -2: return "-2";
    case -1: return "-1";
    case  0: return "P";
    case  1: return "1";
    case  2: return "2";
    case  3: return "3";
    case  4: return "4";
    default: return "P";
    }
}
