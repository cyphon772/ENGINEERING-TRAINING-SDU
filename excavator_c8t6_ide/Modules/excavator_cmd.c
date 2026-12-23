/**
 ******************************************************************************
 * @file    excavator_cmd.c
 * @brief   挖掘机动力执行器统一控制指令分发实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "excavator_cmd.h"
#include "track_motor.h"
#include "turret_motor.h"
#include "linear_actuator.h"
#include <stddef.h>

void ExcavatorCmd_Init(void)
{
    TrackMotor_Init();
    TurretMotor_Init();
    LinearActuator_Init();
}

void ExcavatorCmd_Execute(const ExcavatorCmd_t *cmd)
{
    if (cmd == NULL)
    {
        return;
    }

    switch (cmd->type)
    {
    case CMD_STOP_ALL:
        TrackMotor_StopAll();
        TurretMotor_Stop();
        LinearActuator_StopAll();
        break;

    case CMD_BRAKE_ALL:
        TrackMotor_BrakeAll();
        TurretMotor_Brake();
        LinearActuator_BrakeAll();
        break;

    case CMD_SET_LEFT_TRACK:
        TrackMotor_SetLeft(cmd->param1);
        break;

    case CMD_SET_RIGHT_TRACK:
        TrackMotor_SetRight(cmd->param1);
        break;

    case CMD_DRIVE_TRACKS:
        TrackMotor_Drive(cmd->param1, cmd->param2);
        break;

    case CMD_SET_TURRET:
        TurretMotor_SetSpeed(cmd->param1);
        break;

    case CMD_SET_ACTUATOR_1:
        LinearActuator_SetSpeed(ACTUATOR_1, cmd->param1);
        break;

    case CMD_SET_ACTUATOR_2:
        LinearActuator_SetSpeed(ACTUATOR_2, cmd->param1);
        break;

    case CMD_SET_ACTUATOR_3:
        LinearActuator_SetSpeed(ACTUATOR_3, cmd->param1);
        break;

    default:
        break;
    }
}

void ExcavatorCmd_EmergencyStop(void)
{
    ExcavatorCmd_t stop_cmd = { .type = CMD_STOP_ALL, .param1 = 0, .param2 = 0 };
    ExcavatorCmd_Execute(&stop_cmd);
}
