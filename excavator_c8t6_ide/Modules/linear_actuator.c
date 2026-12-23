/**
 ******************************************************************************
 * @file    linear_actuator.c
 * @brief   挖掘机 3 路电动推杆独立驱动实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "linear_actuator.h"
#include "tb6612_channel.h"
#include "tim.h"
#include "main.h"

static TB6612_Channel_t s_actuators[ACTUATOR_COUNT] = {
    /* ACTUATOR_1 (大臂): D24A #1 Motor D (PB1 TIM3_CH4, PA12/PA15) */
    [ACTUATOR_1] = {
        .htim          = &htim3,
        .tim_channel   = TIM_CHANNEL_4,
        .in1_port      = ACTUATOR1_IN1_GPIO_Port,
        .in1_pin       = ACTUATOR1_IN1_Pin,    /* PA12 */
        .in2_port      = ACTUATOR1_IN2_GPIO_Port,
        .in2_pin       = ACTUATOR1_IN2_Pin,    /* PA15 */
        .invert_dir    = (ACTUATOR1_INVERT_DIR != 0),
        .current_speed = 0
    },
    /* ACTUATOR_2 (小臂): D24A #2 Motor A (PB6 TIM4_CH1, PB3/PB4) */
    [ACTUATOR_2] = {
        .htim          = &htim4,
        .tim_channel   = TIM_CHANNEL_1,
        .in1_port      = ACTUATOR2_IN1_GPIO_Port,
        .in1_pin       = ACTUATOR2_IN1_Pin,    /* PB3 */
        .in2_port      = ACTUATOR2_IN2_GPIO_Port,
        .in2_pin       = ACTUATOR2_IN2_Pin,    /* PB4 */
        .invert_dir    = (ACTUATOR2_INVERT_DIR != 0),
        .current_speed = 0
    },
    /* ACTUATOR_3 (挖斗): D24A #2 Motor B (PB7 TIM4_CH2, PB5/PB8) */
    [ACTUATOR_3] = {
        .htim          = &htim4,
        .tim_channel   = TIM_CHANNEL_2,
        .in1_port      = ACTUATOR3_IN1_GPIO_Port,
        .in1_pin       = ACTUATOR3_IN1_Pin,    /* PB5 */
        .in2_port      = ACTUATOR3_IN2_GPIO_Port,
        .in2_pin       = ACTUATOR3_IN2_Pin,    /* PB8 */
        .invert_dir    = (ACTUATOR3_INVERT_DIR != 0),
        .current_speed = 0
    }
};

void LinearActuator_Init(void)
{
    for (uint8_t i = 0U; i < (uint8_t)ACTUATOR_COUNT; i++)
    {
        TB6612_Init(&s_actuators[i]);
    }
}

void LinearActuator_SetSpeed(LinearActuatorId_t id, int16_t speed)
{
    if (id >= ACTUATOR_COUNT) return;
    TB6612_SetSpeed(&s_actuators[id], speed);
}

void LinearActuator_Extend(LinearActuatorId_t id, uint16_t speed)
{
    if (id >= ACTUATOR_COUNT) return;
    if (speed > TB6612_SPEED_MAX) speed = TB6612_SPEED_MAX;
    TB6612_SetSpeed(&s_actuators[id], (int16_t)speed);
}

void LinearActuator_Retract(LinearActuatorId_t id, uint16_t speed)
{
    if (id >= ACTUATOR_COUNT) return;
    if (speed > TB6612_SPEED_MAX) speed = TB6612_SPEED_MAX;
    TB6612_SetSpeed(&s_actuators[id], (int16_t)(-(int16_t)speed));
}

void LinearActuator_Stop(LinearActuatorId_t id)
{
    if (id >= ACTUATOR_COUNT) return;
    TB6612_Stop(&s_actuators[id]);
}

void LinearActuator_Brake(LinearActuatorId_t id)
{
    if (id >= ACTUATOR_COUNT) return;
    TB6612_Brake(&s_actuators[id]);
}

void LinearActuator_StopAll(void)
{
    for (uint8_t i = 0U; i < (uint8_t)ACTUATOR_COUNT; i++)
    {
        TB6612_Stop(&s_actuators[i]);
    }
}

void LinearActuator_BrakeAll(void)
{
    for (uint8_t i = 0U; i < (uint8_t)ACTUATOR_COUNT; i++)
    {
        TB6612_Brake(&s_actuators[i]);
    }
}

int16_t LinearActuator_GetSpeed(LinearActuatorId_t id)
{
    return (id < ACTUATOR_COUNT) ? TB6612_GetSpeed(&s_actuators[id]) : 0;
}
