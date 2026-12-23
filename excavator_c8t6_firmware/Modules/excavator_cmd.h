/**
 ******************************************************************************
 * @file    excavator_cmd.h
 * @brief   挖掘机动力执行器统一控制指令分发接口（STM32F103C8T6 免焊版）
 *
 * @note    C8T6 免焊方案默认以 2.4GHz PS2 手柄为主控（不占用串口引脚）。
 *          本模块保留完整的统一结构化指令接口 `ExcavatorCmd_Execute()`，
 *          用于解耦上层控制逻辑与底层动力元件，并为未来按 hardware (simplified).md
 *          第 5 节扩展 HC-05 蓝牙模块预留标准接入点。
 ******************************************************************************
 */

#ifndef __EXCAVATOR_CMD_H
#define __EXCAVATOR_CMD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum
{
    CMD_STOP_ALL = 0,       /*!< 全部自由停止 */
    CMD_BRAKE_ALL,          /*!< 全部电子刹车 */
    CMD_SET_LEFT_TRACK,     /*!< 单独控制左履带 (param1 = 速度) */
    CMD_SET_RIGHT_TRACK,    /*!< 单独控制右履带 (param1 = 速度) */
    CMD_DRIVE_TRACKS,       /*!< 差速控制双履带 (param1 = 油门, param2 = 转向) */
    CMD_SET_TURRET,         /*!< 控制云台旋转 (param1 = 云台视角速度) */
    CMD_SET_ACTUATOR_1,     /*!< 独立控制推杆 1 / 大臂 (param1 = 速度) */
    CMD_SET_ACTUATOR_2,     /*!< 独立控制推杆 2 / 小臂 (param1 = 速度) */
    CMD_SET_ACTUATOR_3      /*!< 独立控制推杆 3 / 挖斗 (param1 = 速度) */
} ExcavatorCmdType_t;

typedef struct
{
    ExcavatorCmdType_t type;
    int16_t            param1;
    int16_t            param2;
} ExcavatorCmd_t;

void ExcavatorCmd_Init(void);
void ExcavatorCmd_Execute(const ExcavatorCmd_t *cmd);
void ExcavatorCmd_EmergencyStop(void);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_CMD_H */
