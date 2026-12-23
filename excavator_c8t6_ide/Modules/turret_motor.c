/**
 ******************************************************************************
 * @file    turret_motor.c
 * @brief   挖掘机云台旋转电机驱动实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "turret_motor.h"
#include "tb6612_channel.h"
#include "tim.h"
#include "main.h"

/* 云台 N20：D24A #1 Motor C (PB0 TIM3_CH3, PA10/PA11) */
static TB6612_Channel_t s_turret_motor = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_3,
    .in1_port      = TURRET_IN1_GPIO_Port,
    .in1_pin       = TURRET_IN1_Pin,    /* PA10 */
    .in2_port      = TURRET_IN2_GPIO_Port,
    .in2_pin       = TURRET_IN2_Pin,    /* PA11 */
    .invert_dir    = (TURRET_GEAR_INVERT != 0),
    .current_speed = 0
};

void TurretMotor_Init(void)
{
    TB6612_Init(&s_turret_motor);
}

void TurretMotor_SetSpeed(int16_t turret_speed)
{
    TB6612_SetSpeed(&s_turret_motor, turret_speed);
}

void TurretMotor_RotateCW(uint16_t speed)
{
    if (speed > TB6612_SPEED_MAX) speed = TB6612_SPEED_MAX;
    TurretMotor_SetSpeed((int16_t)speed);
}

void TurretMotor_RotateCCW(uint16_t speed)
{
    if (speed > TB6612_SPEED_MAX) speed = TB6612_SPEED_MAX;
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
