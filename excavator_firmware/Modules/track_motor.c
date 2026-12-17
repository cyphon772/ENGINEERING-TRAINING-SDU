/**
 ******************************************************************************
 * @file    track_motor.c
 * @brief   挖掘机左右履带减速电机驱动实现（2 × 威恒传动 JGB37-520）
 ******************************************************************************
 */

#include "track_motor.h"
#include "tb6612_channel.h"
#include "tim.h"
#include "main.h"

/* 左右履带对应的底层 TB6612 通道实例（static 表示仅本文件可见，实现模块封装） */
static TB6612_Channel_t s_left_track = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_1,        /* PA6 -> TIM3_CH1 */
    .in1_port      = LEFT_TRACK_IN1_GPIO_Port,
    .in1_pin       = LEFT_TRACK_IN1_Pin,   /* PC0 */
    .in2_port      = LEFT_TRACK_IN2_GPIO_Port,
    .in2_pin       = LEFT_TRACK_IN2_Pin,   /* PC1 */
    .invert_dir    = (TRACK_LEFT_INVERT_DIR != 0),
    .current_speed = 0
};

static TB6612_Channel_t s_right_track = {
    .htim          = &htim3,
    .tim_channel   = TIM_CHANNEL_2,        /* PA7 -> TIM3_CH2 */
    .in1_port      = RIGHT_TRACK_IN1_GPIO_Port,
    .in1_pin       = RIGHT_TRACK_IN1_Pin,  /* PC2 */
    .in2_port      = RIGHT_TRACK_IN2_GPIO_Port,
    .in2_pin       = RIGHT_TRACK_IN2_Pin,  /* PC3 */
    .invert_dir    = (TRACK_RIGHT_INVERT_DIR != 0),
    .current_speed = 0
};

/* 编码器累计值（32位有符号整数，用于里程统计） */
static int32_t s_left_total_count  = 0;
static int32_t s_right_total_count = 0;

void TrackMotor_Init(void)
{
    /* 1. 初始化两路电机 PWM 与方向 IO */
    TB6612_Init(&s_left_track);
    TB6612_Init(&s_right_track);

    /* 2. 启动左履带编码器（TIM2: PA0/PA1）与右履带编码器（TIM1: PE9/PE11） */
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);

    /* 3. 计数清零 */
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
    /* 差速混控：右转（turn > 0）时左轮加速、右轮减速 */
    int32_t left  = (int32_t)throttle + (int32_t)turn;
    int32_t right = (int32_t)throttle - (int32_t)turn;

    /* 防止 int32 转 int16 溢出 */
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
    /*
     * 【技巧说明】
     * STM32 的 TIM2->CNT 是 16 位无符号寄存器（0~65535）。
     * 反转时计数器会从 0 往下翻转到 65535，直接强转为 int16_t 就能自动得到
     * 正确的负数脉冲差值（例如 65535 -> -1），读完后立刻归零等待下次采样。
     */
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
    /* 读取前先吸收一次硬件计数器的最新增量 */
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
