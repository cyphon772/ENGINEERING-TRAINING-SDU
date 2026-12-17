/**
 ******************************************************************************
 * @file    excavator_ui.h
 * @brief   80 年代复古质感 IIC OLED 仪表盘与安全状态显示模块
 *
 * @note    【界面设计概览（128x64 单色 OLED）】
 *          1. 开机自检画面：复古终端边框 + "STARTING UP" + 硬件与手柄信号检测进度条
 *          2. 自检通过闪屏：硬件反显闪烁一次 + "RUN AS USUAL, STANDING BY"
 *          3. 正常运行主界面（F1 仪表盘 + 参数同屏）：
 *             - 左侧大框：F1 赛车风格超大挡位显示（P / 1~4 / -1~-4）及当前加速度步进值
 *             - 右侧面板：挖臂模式（IDLE/DIG/LIFT）+ 3 路推杆速度/估算行程/软限位参数
 *             - 底部状态栏：P 挡时横向滚动 "On duty, don't get close"；
 *                           非 P 挡时显示实时速度进度条与油门/刹车状态
 *          4. 信号丢失警报：闪烁显示 "SIGNAL LOST" 并提示所有电机已安全切断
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

/**
 * @brief 显示开机启动与硬件/手柄自检画面（80 年代复古终端风格）
 * @param progress_pct 进度条百分比 (0 ~ 100)
 * @param hw_ok        底盘/云台/推杆外设通道是否就绪
 * @param ps2_ok       是否已检测到 PS2 手柄有效握手信号
 * @param blink_phase  光标闪烁相位
 */
void ExcavatorUI_ShowStartingUp(uint8_t progress_pct, bool hw_ok, bool ps2_ok, bool blink_phase);

/**
 * @brief 自检通过特效：闪一下屏幕 + 显示 "RUN AS USUAL, STANDING BY"
 */
void ExcavatorUI_ShowReadyFlash(void);

/**
 * @brief 渲染正常运行主界面（F1 挡位 + 挖臂参数 + P 挡滚动警示语）
 * @param chassis     底盘状态指针
 * @param arm         挖臂状态与参数指针
 * @param turret_spd  云台当前速度 (-1000 ~ +1000)
 * @param tick_ms     系统运行毫秒数（用于驱动 P 挡文字平滑滚动）
 */
void ExcavatorUI_RenderMain(const ChassisState_t *chassis,
                            const ArmState_t *arm,
                            int16_t turret_spd,
                            uint32_t tick_ms);

/**
 * @brief 渲染手柄信号丢失安全警报画面 ("SIGNAL LOST")
 * @param blink_phase 闪烁相位（用于复古反白告警条）
 */
void ExcavatorUI_ShowSignalLost(bool blink_phase);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_UI_H */
