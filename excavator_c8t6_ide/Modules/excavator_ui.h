/**
 ******************************************************************************
 * @file    excavator_ui.h
 * @brief   80 年代复古质感 IIC OLED 仪表盘与安全状态显示模块（STM32F103C8T6 版）
 ******************************************************************************
 */

#ifndef __EXCAVATOR_UI_H
#define __EXCAVATOR_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "chassis_control.h"
#include "arm_control.h"

void ExcavatorUI_ShowStartingUp(uint8_t progress_pct, bool hw_ok, bool ps2_ok, bool blink_phase);
void ExcavatorUI_ShowReadyFlash(void);
void ExcavatorUI_RenderMain(const ChassisState_t *chassis,
                            const ArmState_t *arm,
                            int16_t turret_spd,
                            uint32_t tick_ms);
void ExcavatorUI_ShowSignalLost(bool blink_phase);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_UI_H */
