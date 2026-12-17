/**
 ******************************************************************************
 * @file    turret_motor.c
 * @brief   挖掘机云台旋转电机驱动实现（12V N20 + 双齿轮反向补偿）
 ******************************************************************************
 */

#include "turret_motor.h"
#include "tb6612_channel.h"
#include "tim.h"
#include "main.h"

/* 云台 N20 电机对应的底层 TB6612 通道实例 */
static TB6612_Channel_t s_turret_motor = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_3,     /* PB0 -> TIM3_CH3 */
    .in1_port      = TURRET_IN1_GPIO_Port,
    .in1_pin       = TURRET_IN1_Pin,    /* PC4 */
    .in2_port      = TURRET_IN2_GPIO_Port,
    .in2_pin       = TURRET_IN2_Pin,    /* PC5 */
    /* 双齿轮啮合导致电机转向与云台转向相反，因此 invert_dir 默认为 true */
    .invert_dir    = (TURRET_GEAR_INVERT != 0),
    .current_speed = 0
};

void TurretMotor_Init(void)
{
    TB6612_Init(&s_turret_motor);
}

void TurretMotor_SetSpeed(int16_t turret_speed)
{
    /*
     * TB6612_SetSpeed 内部会自动根据 invert_dir 取反电机输出方向，
     * 所以这里直接传入“云台视角”的速度值即可。
     */
    TB6612_SetSpeed(&s_turret_motor, turret_speed);
}

void TurretMotor_RotateCW(uint16_t speed)
{
    if (speed > TB6612_SPEED_MAX)
    {
        speed = TB6612_SPEED_MAX;
    }
    TurretMotor_SetSpeed((int16_t)speed);
}

void TurretMotor_RotateCCW(uint16_t speed)
{
    if (speed > TB6612_SPEED_MAX)
    {
        speed = TB6612_SPEED_MAX;
    }
    TurretMotor_SetSpeed((int16_t)(-(int16_t)speed));
}

void TurretMotor_Stop(void)
{
    TB6612_Stop(&s_turret_motor);
}

void TurretMotor_Brake(void)
{
    TB6612_Brake(&s_turret_motor);
}

int16_t TurretMotor_GetSpeed(void)
{
    return TB6612_GetSpeed(&s_turret_motor);
}
