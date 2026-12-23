/**
 ******************************************************************************
 * @file    excavator_app.c
 * @brief   挖掘机主控顶层应用调度、云台控制与电气安全自检实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "excavator_app.h"
#include "excavator_cmd.h"
#include "excavator_ui.h"
#include "ps2_controller.h"
#include "oled_ssd1306.h"
#include "chassis_control.h"
#include "turret_motor.h"
#include "arm_control.h"
#include "edf_fan.h"
#include "tim.h"
#include "main.h"

static PS2_State_t s_ps2;
static uint32_t    s_last_ctrl_tick = 0U;
static uint32_t    s_last_ui_tick   = 0U;
static int16_t     s_turret_speed   = 0;
static bool        s_was_lost       = false;

/* C8T6 核心板板载 PC13 LED 为低电平点亮 (RESET = 亮, SET = 灭) */
static inline void status_led_on(void)     { HAL_GPIO_WritePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin, GPIO_PIN_RESET); }
static inline void status_led_toggle(void) { HAL_GPIO_TogglePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin); }

/**
 * @brief 检测 2 路履带电机、1 路云台电机、3 路电推杆对应的定时器与编码器外设是否就绪
 */
static bool check_power_channels_ready(void)
{
    bool tim3_on = ((TIM3->CR1 & TIM_CR1_CEN) != 0U);
    bool tim4_on = ((TIM4->CR1 & TIM_CR1_CEN) != 0U);
    bool enc1_on = ((TIM1->CR1 & TIM_CR1_CEN) != 0U);
    bool enc2_on = ((TIM2->CR1 & TIM_CR1_CEN) != 0U);
    return (tim3_on && tim4_on && enc1_on && enc2_on);
}

void ExcavatorApp_Init(void)
{
    /* 1. 立即点亮 OLED 显示复古 "STARTING UP" 启动画面 */
    OLED_Init();
    ExcavatorUI_ShowStartingUp(15U, false, false, true);

    /* 2. 初始化全部 6 路动力通道、底盘/挖臂逻辑、航模涵道风扇电调与 PS2 手柄 */
    ExcavatorCmd_Init();
    Chassis_Init();
    ArmControl_Init();
    EdfFan_Init();
    PS2_Init();

    bool hw_ok  = check_power_channels_ready();
    bool ps2_ok = false;

    ExcavatorUI_ShowStartingUp(55U, hw_ok, false, false);

    /* 3. 电气安全开机自检：等待动力通道就绪 + 收到 PS2 手柄有效握手信号 */
    uint32_t blink_tick = HAL_GetTick();
    bool     blink      = true;

    while (!(hw_ok && ps2_ok))
    {
        hw_ok  = check_power_channels_ready();
        ps2_ok = PS2_Poll(&s_ps2);

        if ((HAL_GetTick() - blink_tick) >= 250U)
        {
            blink_tick = HAL_GetTick();
            blink = !blink;
            status_led_toggle(); /* 等待手柄连接时板载 PC13 LED 闪烁 */
            ExcavatorUI_ShowStartingUp(ps2_ok ? 100U : 75U, hw_ok, ps2_ok, blink);
        }

        HAL_Delay(20U);
    }

    /* 4. 自检通过：闪屏一次并显示 "RUN AS USUAL, STANDING BY" */
    ExcavatorUI_ShowStartingUp(100U, true, true, false);
    HAL_Delay(200U);
    ExcavatorUI_ShowReadyFlash();

    /* 5. 默认进入 P 挡待命，板载 PC13 LED 常亮表示无线链路正常 */
    Chassis_ForcePark();
    TurretMotor_Stop();
    ArmControl_EmergencyStop();
    EdfFan_EmergencyStop();
    status_led_on();

    s_turret_speed   = 0;
    s_was_lost       = false;
    s_last_ctrl_tick = HAL_GetTick();
    s_last_ui_tick   = HAL_GetTick();
}

void ExcavatorApp_Loop(void)
{
    uint32_t now = HAL_GetTick();

    /* 1. 每 20ms (50Hz) 采样 PS2 手柄并执行整车控制 */
    if ((now - s_last_ctrl_tick) >= APP_CONTROL_PERIOD_MS)
    {
        uint32_t dt = now - s_last_ctrl_tick;
        s_last_ctrl_tick = now;

        PS2_Poll(&s_ps2);

        if (!s_ps2.connected)
        {
            /* 电气安全失控保护：丢失手柄信号时立刻切断全部 6 路输出与涵道风扇 */
            Chassis_EmergencyStop();
            TurretMotor_Stop();
            ArmControl_EmergencyStop();
            EdfFan_EmergencyStop();
            s_turret_speed = 0;
            s_was_lost = true;
        }
        else
        {
            /* 信号恢复时安全切回 P 挡，防止车体窜动 */
            if (s_was_lost)
            {
                Chassis_ForcePark();
                status_led_on();
                s_was_lost = false;
            }

            /* A. 底盘 F1 挡位切换（方块=升档，叉号 X=降档） */
            if (PS2_JustPressed(&s_ps2, PS2_BTN_SQUARE))
            {
                Chassis_ShiftUp();
            }
            if (PS2_JustPressed(&s_ps2, PS2_BTN_CROSS))
            {
                Chassis_ShiftDown();
            }

            /* B. 底盘 RT 油门 / LT 刹车 / 左摇杆 X 轴差速转向 */
            bool rt_held = PS2_IsHeld(&s_ps2, PS2_BTN_RT);
            bool lt_held = PS2_IsHeld(&s_ps2, PS2_BTN_LT);
            Chassis_Update(rt_held, lt_held, s_ps2.lx);

            /* B2. 航模涵道风扇（仅正挡位 1~4 且按油门时按挡位加速，4 档直接满转速！） */
            EdfFan_Update(Chassis_GetState()->gear, rt_held, lt_held);

            /* C. 云台右摇杆 X 轴线性调速（右摆=俯视顺时针，自动补偿倒插 N20 + 双齿轮反向） */
            s_turret_speed = (int16_t)(((int32_t)s_ps2.rx * APP_TURRET_MAX_SPEED) / 1000);
            TurretMotor_SetSpeed(s_turret_speed);

            /* D. 挖臂三推杆协同控制（十字键上=抬起，十字键下=挖土） */
            ArmControl_Update(PS2_IsHeld(&s_ps2, PS2_BTN_UP),
                              PS2_IsHeld(&s_ps2, PS2_BTN_DOWN),
                              dt);
        }
    }

    /* 2. 每 100ms (10Hz) 刷新一次 80 年代复古 OLED 仪表盘 */
    if ((now - s_last_ui_tick) >= APP_UI_REFRESH_PERIOD_MS)
    {
        s_last_ui_tick = now;

        if (!s_ps2.connected)
        {
            bool blink = (((now / 300U) & 1U) != 0U);
            status_led_toggle(); /* 信号丢失时 PC13 LED 快闪告警 */
            ExcavatorUI_ShowSignalLost(blink);
        }
        else
        {
            ExcavatorUI_RenderMain(Chassis_GetState(),
                                   ArmControl_GetState(),
                                   s_turret_speed,
                                   now);
        }
    }
}
