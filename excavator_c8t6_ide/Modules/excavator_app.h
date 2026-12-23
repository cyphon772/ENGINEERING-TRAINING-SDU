/**
 ******************************************************************************
 * @file    excavator_app.h
 * @brief   挖掘机主控顶层应用调度与电气安全自检模块（STM32F103C8T6 免焊核心板版）
 ******************************************************************************
 */

#ifndef __EXCAVATOR_APP_H
#define __EXCAVATOR_APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/** 云台右摇杆满偏时的最大旋转 PWM 速度（0 ~ 1000） */
#define APP_TURRET_MAX_SPEED        (800)

/** 主控制循环周期：20ms (50Hz) */
#define APP_CONTROL_PERIOD_MS       (20U)

/** OLED 仪表盘刷新周期：100ms (10Hz) */
#define APP_UI_REFRESH_PERIOD_MS    (100U)

void ExcavatorApp_Init(void);
void ExcavatorApp_Loop(void);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_APP_H */
