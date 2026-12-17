/**
 ******************************************************************************
 * @file    tb6612_channel.c
 * @brief   单路 TB6612FNG 直流电机驱动通道实现文件
 ******************************************************************************
 */

#include "tb6612_channel.h"

/**
 * @brief 内部辅助函数：将速度限幅到 [-TB6612_SPEED_MAX, +TB6612_SPEED_MAX]
 */
static int16_t clamp_speed(int16_t speed)
{
    if (speed > TB6612_SPEED_MAX)
    {
        return TB6612_SPEED_MAX;
    }
    if (speed < -TB6612_SPEED_MAX)
    {
        return -TB6612_SPEED_MAX;
    }
    return speed;
}

void TB6612_Init(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    /* 1. 先确保方向引脚为低电平（停止状态），防止上电瞬间电机误动 */
    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_RESET);

    /* 2. 将 PWM 占空比清零，并启动定时器该通道的 PWM 输出 */
    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_TIM_PWM_Start(ch->htim, ch->tim_channel);

    ch->current_speed = 0;
}

void TB6612_SetSpeed(TB6612_Channel_t *ch, int16_t speed)
{
    int16_t clamped;
    int16_t hw_speed;
    uint32_t pwm_duty;

    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    /* 1. 限幅并记录逻辑速度（调用者看到的逻辑方向速度） */
    clamped = clamp_speed(speed);
    ch->current_speed = clamped;

    /* 2. 如果速度为 0，直接进入自由停止状态 */
    if (clamped == 0)
    {
        TB6612_Stop(ch);
        return;
    }

    /* 3. 如果配置了软件方向反转（例如云台双齿轮反向、或电机线接反），在此取反 */
    hw_speed = ch->invert_dir ? (int16_t)(-clamped) : clamped;

    /* 4. 根据最终硬件方向设置 IN1 / IN2 电平，并取绝对值作为 PWM 占空比 */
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

    /* 5. 更新定时器比较寄存器 CCR，实时改变 PWM 占空比 */
    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, pwm_duty);
}

void TB6612_Stop(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_RESET);
    ch->current_speed = 0;
}

void TB6612_Brake(TB6612_Channel_t *ch)
{
    if (ch == NULL || ch->htim == NULL)
    {
        return;
    }

    /* IN1=1 且 IN2=1 使 H 桥下管/上管短接电机两端，产生电磁制动效果 */
    __HAL_TIM_SET_COMPARE(ch->htim, ch->tim_channel, 0U);
    HAL_GPIO_WritePin(ch->in1_port, ch->in1_pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ch->in2_port, ch->in2_pin, GPIO_PIN_SET);
    ch->current_speed = 0;
}

int16_t TB6612_GetSpeed(const TB6612_Channel_t *ch)
{
    if (ch == NULL)
    {
        return 0;
    }
    return ch->current_speed;
}
