/**
 ******************************************************************************
 * @file    excavator_app.c
 * @brief   挖掘机主控顶层应用调度、云台控制与电气安全自检实现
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
#include "tim.h"
#include "main.h"

static PS2_State_t s_ps2;
static uint32_t    s_last_ctrl_tick = 0U;
static uint32_t    s_last_ui_tick   = 0U;
static int16_t     s_turret_speed   = 0;
static bool        s_was_lost       = false;

/**
 * @brief 检测 2 路履带电机、1 路云台电机、3 路电推杆对应的硬件定时器与 PWM 通道是否就绪
 * @note  【硬件说明】
 *        紫色 D24A (TB6612) 模块没有电流/故障回传引脚，因此单片机层面主要检测：
 *          - TIM3（左/右履带、云台、丝杆1）与 TIM4（丝杆2、丝杆3）定时器已启动运行
 *          - TIM1/TIM2（左右履带编码器）已使能计数
 *        以及通过 PS2 SPI 协议真实双向检测手柄信号！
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
    /* 1. 初始化 OLED 并立即点亮显示复古 "STARTING UP" 画面 */
    OLED_Init();
    ExcavatorUI_ShowStartingUp(15U, false, false, true);

    /* 2. 初始化全部底层动力模块、串口/蓝牙指令接口、底盘与挖臂逻辑、PS2 手柄 */
    ExcavatorCmd_Init();
    Chassis_Init();
    ArmControl_Init();
    PS2_Init();

    bool hw_ok  = check_power_channels_ready();
    bool ps2_ok = false;

    ExcavatorUI_ShowStartingUp(55U, hw_ok, false, false);

    /*
     * 3. 电气安全开机自检：
     *    持续轮询直到所有动力通道就绪 且 收到来自 PS2 手柄的有效信号（0x5A 握手）。
     *    等待期间依然允许 USB/蓝牙串口指令响应，并闪烁板载 DEBUG_LED (PC13) 提示等待手柄。
     */
    uint32_t blink_tick = HAL_GetTick();
    bool     blink      = true;

    while (!(hw_ok && ps2_ok))
    {
        ExcavatorCmd_Poll();

        hw_ok  = check_power_channels_ready();
        ps2_ok = PS2_Poll(&s_ps2);

        if ((HAL_GetTick() - blink_tick) >= 250U)
        {
            blink_tick = HAL_GetTick();
            blink = !blink;
            HAL_GPIO_TogglePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin);
            ExcavatorUI_ShowStartingUp(ps2_ok ? 100U : 75U, hw_ok, ps2_ok, blink);
        }

        HAL_Delay(20U);
    }

    /* 4. 全部信号检测通过：进度条拉满 -> 闪屏一次 -> 显示 "RUN AS USUAL, STANDING BY" */
    ExcavatorUI_ShowStartingUp(100U, true, true, false);
    HAL_Delay(200U);
    ExcavatorUI_ShowReadyFlash();

    /* 5. 默认进入 P 挡待命 */
    Chassis_ForcePark();
    TurretMotor_Stop();
    ArmControl_EmergencyStop();
    HAL_GPIO_WritePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin, GPIO_PIN_SET);

    s_turret_speed   = 0;
    s_was_lost       = false;
    s_last_ctrl_tick = HAL_GetTick();
    s_last_ui_tick   = HAL_GetTick();
}

void ExcavatorApp_Loop(void)
{
    uint32_t now = HAL_GetTick();

    /* 1. 持续处理 USB / 蓝牙串口中断接收的文本指令 */
    ExcavatorCmd_Poll();

    /* 2. 每 20ms (50Hz) 执行一次 PS2 手柄采样与整车运动控制 */
    if ((now - s_last_ctrl_tick) >= APP_CONTROL_PERIOD_MS)
    {
        uint32_t dt = now - s_last_ctrl_tick;
        s_last_ctrl_tick = now;

        PS2_Poll(&s_ps2);

        if (!s_ps2.connected)
        {
            /*
             * 【电气安全失控保护 (Failsafe)】
             * 检测到 PS2 手柄信号丢失 -> 立刻切断所有 6 路电机/推杆输出！
             */
            Chassis_EmergencyStop();
            TurretMotor_Stop();
            ArmControl_EmergencyStop();
            s_turret_speed = 0;
            s_was_lost = true;
        }
        else
        {
            /* 信号从丢失状态恢复时，强制切回 P 挡，防止车子突然窜出！ */
            if (s_was_lost)
            {
                Chassis_ForcePark();
                s_was_lost = false;
            }

            /* --- A. 底盘 F1 挡位切换（方块=升档，叉号 X=降档，边沿单次触发） --- */
            if (PS2_JustPressed(&s_ps2, PS2_BTN_SQUARE))
            {
                Chassis_ShiftUp();
            }
            if (PS2_JustPressed(&s_ps2, PS2_BTN_CROSS))
            {
                Chassis_ShiftDown();
            }

            /* --- B. 底盘油门(RT)、刹车(LT) 与 左摇杆 X 轴差速转向 --- */
            Chassis_Update(PS2_IsHeld(&s_ps2, PS2_BTN_RT),
                           PS2_IsHeld(&s_ps2, PS2_BTN_LT),
                           s_ps2.lx);

            /*
             * --- C. 云台旋转控制（右摇杆 X 轴线性调速） ---
             * 约定（从上往下俯视）：
             *   - 右摇杆向右摆 (rx > 0) -> 云台顺时针旋转（正方向）
             *   - 右摇杆向左摆 (rx < 0) -> 云台逆时针旋转（负方向）
             * 由于 N20 电机倒插 + 双齿轮啮合，TurretMotor 内部已配置 TURRET_GEAR_INVERT=1，
             * 当传入正值时电机自动逆时针转，从而带动云台顺时针转！
             */
            s_turret_speed = (int16_t)(((int32_t)s_ps2.rx * APP_TURRET_MAX_SPEED) / 1000);
            TurretMotor_SetSpeed(s_turret_speed);

            /* --- D. 挖臂三推杆协同控制（十字键上=抬起程序，十字键下=挖土程序） --- */
            ArmControl_Update(PS2_IsHeld(&s_ps2, PS2_BTN_UP),
                              PS2_IsHeld(&s_ps2, PS2_BTN_DOWN),
                              dt);
        }
    }

    /* 3. 每 100ms (10Hz) 刷新一次 80 年代复古 OLED 仪表盘 */
    if ((now - s_last_ui_tick) >= APP_UI_REFRESH_PERIOD_MS)
    {
        s_last_ui_tick = now;

        if (!s_ps2.connected)
        {
            bool blink = (((now / 300U) & 1U) != 0U);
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
