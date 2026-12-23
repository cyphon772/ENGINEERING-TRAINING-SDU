/**
 ******************************************************************************
 * @file    edf_fan.c
 * @brief   独立供电航模涵道风扇（无刷电调 ESC）50Hz 信号控制实现（C8T6 PB9）
 ******************************************************************************
 */

#include "edf_fan.h"
#include "tim.h"
#include "main.h"

/* TIM4 = 18000Hz -> 360 ticks = 20.000ms (50.000Hz) */
#define EDF_PWM_PERIOD_TICKS    (360U)
#define EDF_PWM_MIN_TICKS       (18U)   /* 18 / 18000 = 1.000ms (1000us, 0% 停转/解锁) */
#define EDF_PWM_MAX_TICKS       (36U)   /* 36 / 18000 = 2.000ms (2000us, 100% 满转速) */

static const uint8_t s_gear_throttle_table[5] = {
    0U,                 /* P 档：关闭 */
    EDF_THROTTLE_G1,    /* +1 档 */
    EDF_THROTTLE_G2,    /* +2 档 */
    EDF_THROTTLE_G3,    /* +3 档 */
    EDF_THROTTLE_G4     /* +4 档：直接满转速 */
};

/* 以下变量在主循环与 TIM4 中断之间共享，使用 volatile 保证实时可见 */
static volatile uint16_t s_tick_idx     = 0U;
static volatile uint16_t s_active_ticks = EDF_PWM_MIN_TICKS;
static volatile uint16_t s_target_ticks = EDF_PWM_MIN_TICKS;
static uint8_t           s_cur_pct      = 0U;

/**
 * @brief 将油门百分比 (0~100%) 换算为 TIM4 tick 数 (18~36，对应 1000~2000us)
 */
static void apply_throttle_pct(uint8_t pct)
{
    if (pct > 100U) pct = 100U;
    s_cur_pct = pct;

    /* 四舍五入映射到 [18, 36] ticks */
    uint16_t ticks = (uint16_t)(EDF_PWM_MIN_TICKS +
                     (((uint32_t)pct * (EDF_PWM_MAX_TICKS - EDF_PWM_MIN_TICKS) + 50U) / 100U));
    s_target_ticks = ticks;
}

void EdfFan_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 1. 初始化 PB9 为推挽输出（高速模式确保 50Hz 脉宽边沿干脆利落），默认低电平 */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(EDF_FAN_GPIO_Port, EDF_FAN_Pin, GPIO_PIN_RESET);

    GPIO_InitStruct.Pin   = EDF_FAN_Pin;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(EDF_FAN_GPIO_Port, &GPIO_InitStruct);

    /* 2. 默认输出 1000us (0% 油门)，确保无刷电调安全完成上电解锁音 */
    s_tick_idx     = 0U;
    s_active_ticks = EDF_PWM_MIN_TICKS;
    s_target_ticks = EDF_PWM_MIN_TICKS;
    s_cur_pct      = 0U;

    /* 3. 开启 TIM4 更新中断（优先级设为 2，高于 SysTick，保证脉宽零抖动） */
    HAL_NVIC_SetPriority(TIM4_IRQn, 2U, 0U);
    HAL_NVIC_EnableIRQ(TIM4_IRQn);
    HAL_TIM_Base_Start_IT(&htim4);
}

void EdfFan_Update(int8_t gear, bool rt_pressed, bool lt_pressed)
{
    uint8_t desired_pct = 0U;

    /* 仅当正挡位 (1~4) 且 按住油门 RT 且 未踩刹车 LT 时开启风扇 */
    if ((gear > 0) && rt_pressed && (!lt_pressed))
    {
        if (gear > 4) gear = 4;
        desired_pct = s_gear_throttle_table[gear];
    }

    /* 若目标为 0（松开油门 / 刹车 / 换入 P 或倒挡），立刻归零停转 */
    if (desired_pct == 0U)
    {
        apply_throttle_pct(0U);
        return;
    }

    /* 加速/换挡平滑过渡，避免独立航模电池瞬间拉低电压 */
    if (s_cur_pct < desired_pct)
    {
        uint16_t next = (uint16_t)s_cur_pct + EDF_RAMP_STEP_PCT;
        if (next > desired_pct) next = desired_pct;
        apply_throttle_pct((uint8_t)next);
    }
    else if (s_cur_pct > desired_pct)
    {
        int16_t next = (int16_t)s_cur_pct - (int16_t)EDF_RAMP_STEP_PCT;
        if (next < (int16_t)desired_pct) next = (int16_t)desired_pct;
        apply_throttle_pct((uint8_t)next);
    }
}

void EdfFan_EmergencyStop(void)
{
    apply_throttle_pct(0U);
}

uint8_t EdfFan_GetThrottlePct(void)
{
    return s_cur_pct;
}

void EdfFan_Tim4IsrTick(void)
{
    if (s_tick_idx == 0U)
    {
        s_active_ticks = s_target_ticks;
        EDF_FAN_GPIO_Port->BSRR = EDF_FAN_Pin;
    }
    else if (s_tick_idx == s_active_ticks)
    {
        EDF_FAN_GPIO_Port->BRR = EDF_FAN_Pin;
    }

    s_tick_idx++;
    if (s_tick_idx >= EDF_PWM_PERIOD_TICKS)
    {
        s_tick_idx = 0U;
    }
}
