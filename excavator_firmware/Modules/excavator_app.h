/**
 ******************************************************************************
 * @file    excavator_app.h
 * @brief   挖掘机主控顶层应用调度与电气安全自检模块
 *
 * @note    本模块将所有独立子模块串联成完整的挖掘机控制系统：
 *            - PS2 无线手柄接收与断连检测（ps2_controller）
 *            - 底盘 F1 风格九档加速度与差速转向（chassis_control）
 *            - 云台 N20 电机右摇杆 X 轴线性调速（turret_motor）
 *            - 三推杆挖土 / 抬起联动控制（arm_control）
 *            - 80 年代复古 OLED 仪表盘与安全告警（excavator_ui）
 *            - USB/蓝牙调试串口指令（excavator_cmd）
 ******************************************************************************
 */

#ifndef __EXCAVATOR_APP_H
#define __EXCAVATOR_APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** 云台右摇杆满偏时的最大旋转 PWM 速度（0 ~ 1000，可在调试时按需微调） */
#define APP_TURRET_MAX_SPEED        (800)

/** 主控制循环周期（毫秒）：20ms = 50Hz，保证摇杆与加速度手感细腻 */
#define APP_CONTROL_PERIOD_MS       (20U)

/** OLED 刷新周期（毫秒）：100ms = 10Hz，兼顾流畅滚动与低 CPU 占用 */
#define APP_UI_REFRESH_PERIOD_MS    (100U)

/**
 * @brief 系统上电初始化与电气安全开机自检流程
 *        1. OLED 显示 "STARTING UP"
 *        2. 检测 6 路电机/推杆通道硬件定时器就绪 + 主动等待 PS2 手柄握手信号
 *        3. 全部通过后闪屏一次，显示 "RUN AS USUAL, STANDING BY"
 *        4. 自动切入默认 P 挡进入正常工作状态
 */
void ExcavatorApp_Init(void);

/**
 * @brief 主循环调度函数（在 main.c 的 while(1) 中持续调用）
 */
void ExcavatorApp_Loop(void);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_APP_H */
