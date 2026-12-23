/**
 ******************************************************************************
 * @file    tb6612_channel.c
 * @brief   单路 TB6612FNG 直流电机驱动通道实现文件（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "tb6612_channel.h"

static int16_t clamp_speed(int16_t speed)
{
    if (speed > TB6612_SPEED_MAX)  return TB6612_SPEED_MAX;
    if (speed < -TB6612_SPEED_MAX) return -TB6612_SPEED_MAX;
    return speed;
}

void TB6612_Init(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_RESET);

    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_TIM_PWM_Start(ch->htim, ch->tim_channel);
    ch->current_speed = 0;
}

void TB6612_SetSpeed(TB6612_Channel_t *ch, int16_t speed)
{
    int16_t  clamped;
    int16_t  hw_speed;
    uint32_t pwm_duty;

    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    clamped = clamp_speed(speed);
    ch->current_speed = clamped;

    if (clamped == 0)
    {
        TB6612_Stop(ch);
        return;
    }

    hw_speed = ch->invert_dir ? (int16_t)(-clamped) : clamped;

    if (hw_speed > 0)
    {
        HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_RESET);
        pwm_duty = (uint32_t)hw_speed;
    }
    else
    {
        HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_SET);
        pwm_duty = (uint32_t)(-hw_speed);
    }

    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, pwm_duty);
}

void TB6612_Stop(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL) return;

    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_RESET);
    ch->current_speed = 0;
}

void TB6612_Brake(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL) return;

    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_SET);
    ch->current_speed = 0;
}

int16_t TB6612_GetSpeed(const TB6612_Channel_t *ch)
{
    return (ch != NULL) ? ch->current_speed : 0;
}
