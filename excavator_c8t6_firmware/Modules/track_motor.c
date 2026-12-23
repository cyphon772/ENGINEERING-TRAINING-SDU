/**
 ******************************************************************************
 * @file    track_motor.c
 * @brief   挖掘机左右履带减速电机驱动实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "track_motor.h"
#include "tb6612_channel.h"
#include "tim.h"
#include "main.h"

/* 左履带：D24A #1 Motor A (PA6 TIM3_CH1, PA2/PA3, 编码器 PA0/PA1 TIM2) */
static TB6612_Channel_t s_left_track = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_1,
    .in1_port      = LEFT_TRACK_IN1_GPIO_Port,
    .in1_pin       = LEFT_TRACK_IN1_Pin,   /* PA2 */
    .in2_port      = LEFT_TRACK_IN2_GPIO_Port,
    .in2_pin       = LEFT_TRACK_IN2_Pin,   /* PA3 */
    .invert_dir    = (TRACK_LEFT_INVERT_DIR != 0),
    .current_speed = 0
};

/* 右履带：D24A #1 Motor B (PA7 TIM3_CH2, PA4/PA5, 编码器 PA8/PA9 TIM1) */
static TB6612_Channel_t s_right_track = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_2,
    .in1_port      = RIGHT_TRACK_IN1_GPIO_Port,
    .in1_pin       = RIGHT_TRACK_IN1_Pin,  /* PA4 */
    .in2_port      = RIGHT_TRACK_IN2_GPIO_Port,
    .in2_pin       = RIGHT_TRACK_IN2_Pin,  /* PA5 */
    .invert_dir    = (TRACK_RIGHT_INVERT_DIR != 0),
    .current_speed = 0
};

static int32_t s_left_total_count  = 0;
static int32_t s_right_total_count = 0;

void TrackMotor_Init(void)
{
    TB6612_Init(&s_left_track);
    TB6612_Init(&s_right_track);

    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
    TrackMotor_ResetEncoders();
}

void TrackMotor_SetLeft(int16_t speed)
{
    TB6612_SetSpeed(&s_left_track, speed);
}

void TrackMotor_SetRight(int16_t speed)
{
    TB6612_SetSpeed(&s_right_track, speed);
}

void TrackMotor_SetBoth(int16_t left_speed, int16_t right_speed)
{
    TB6612_SetSpeed(&s_left_track, left_speed);
    TB6612_SetSpeed(&s_right_track, right_speed);
}

void TrackMotor_Drive(int16_t throttle, int16_t turn)
{
    int32_t left  = (int32_t)throttle + (int32_t)turn;
    int32_t right = (int32_t)throttle - (int32_t)turn;

    if (left > TB6612_SPEED_MAX)   left  = TB6612_SPEED_MAX;
    if (left < -TB6612_SPEED_MAX)  left  = -TB6612_SPEED_MAX;
    if (right > TB6612_SPEED_MAX)  right = TB6612_SPEED_MAX;
    if (right < -TB6612_SPEED_MAX) right = -TB6612_SPEED_MAX;

    TrackMotor_SetBoth((int16_t)left, (int16_t)right);
}

void TrackMotor_StopAll(void)
{
    TB6612_Stop(&s_left_track);
    TB6612_Stop(&s_right_track);
}

void TrackMotor_BrakeAll(void)
{
    TB6612_Brake(&s_left_track);
    TB6612_Brake(&s_right_track);
}

int16_t TrackMotor_ReadLeftEncoderDelta(void)
{
    int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(&htim2);
    __HAL_TIM_SET_COUNTER(&htim2, 0U);
    delta = (int16_t)(delta * TRACK_LEFT_ENCODER_SIGN);
    s_left_total_count += (int32_t)delta;
    return delta;
}

int16_t TrackMotor_ReadRightEncoderDelta(void)
{
    int16_t delta = (int16_t)__HAL_TIM_GET_COUNTER(&htim1);
    __HAL_TIM_SET_COUNTER(&htim1, 0U);
    delta = (int16_t)(delta * TRACK_RIGHT_ENCODER_SIGN);
    s_right_total_count += (int32_t)delta;
    return delta;
}

int32_t TrackMotor_GetLeftTotalCount(void)
{
    (void)TrackMotor_ReadLeftEncoderDelta();
    return s_left_total_count;
}

int32_t TrackMotor_GetRightTotalCount(void)
{
    (void)TrackMotor_ReadRightEncoderDelta();
    return s_right_total_count;
}

void TrackMotor_ResetEncoders(void)
{
    __HAL_TIM_SET_COUNTER(&htim2, 0U);
    __HAL_TIM_SET_COUNTER(&htim1, 0U);
    s_left_total_count  = 0;
    s_right_total_count = 0;
}

int16_t TrackMotor_GetLeftSpeed(void)
{
    return TB6612_GetSpeed(&s_left_track);
}

int16_t TrackMotor_GetRightSpeed(void)
{
    return TB6612_GetSpeed(&s_right_track);
}
