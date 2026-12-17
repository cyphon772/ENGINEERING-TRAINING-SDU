/**
 ******************************************************************************
 * @file    excavator_cmd.c
 * @brief   挖掘机统一控制指令与串口/蓝牙中断接收实现
 ******************************************************************************
 */

#include "excavator_cmd.h"
#include "track_motor.h"
#include "turret_motor.h"
#include "linear_actuator.h"
#include "usart.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* 单条文本指令最大长度（字节） */
#define CMD_LINE_BUF_SIZE   (64U)

/**
 * @brief 单路串口的中断接收上下文结构体
 * @note  使用 volatile 修饰会在“中断”和“主循环”之间共享的变量，
 *        防止编译器优化掉主循环对标志位的读取！
 */
typedef struct
{
    UART_HandleTypeDef *huart;
    uint8_t             rx_byte;                   /*!< HAL 单字节中断接收缓存 */
    char                buf[CMD_LINE_BUF_SIZE];    /*!< 正在拼接的一行字符 */
    uint8_t             len;                       /*!< 当前已接收字节数 */
    volatile bool       line_ready;                /*!< 标志位：true 表示已收到完整一行指令 */
} UartCmdChannel_t;

static UartCmdChannel_t s_usb_uart = { .huart = &huart1 };  /* Type-C CH340C 调试口 */
static UartCmdChannel_t s_bt_uart  = { .huart = &huart2 };  /* HC-05 蓝牙模块 */

/* 内部辅助函数：通过指定串口发送字符串 */
static void uart_send_str(UART_HandleTypeDef *huart, const char *str)
{
    if (huart == NULL || str == NULL)
    {
        return;
    }
    HAL_UART_Transmit(huart, (uint8_t *)str, (uint16_t)strlen(str), 50U);
}

/* 内部辅助函数：重启单字节串口中断接收 */
static void uart_start_rx_it(UartCmdChannel_t *ch)
{
    if (ch == NULL || ch->huart == NULL)
    {
        return;
    }
    HAL_UART_Receive_IT(ch->huart, &ch->rx_byte, 1U);
}

/* 内部辅助函数：将单字节压入行缓冲（仅在中断回调中调用，保证极快执行） */
static void uart_isr_push_byte(UartCmdChannel_t *ch)
{
    uint8_t c = ch->rx_byte;

    /* 若上一条指令主循环还没处理完，丢弃新字节并等待，避免覆盖缓冲区 */
    if (!ch->line_ready)
    {
        if (c == '\r' || c == '\n')
        {
            if (ch->len > 0U)
            {
                ch->buf[ch->len] = '\0';
                ch->line_ready = true;
            }
        }
        else if (ch->len < (CMD_LINE_BUF_SIZE - 1U))
        {
            ch->buf[ch->len++] = (char)c;
        }
        else
        {
            /* 缓冲区溢出则自动复位重新接收 */
            ch->len = 0U;
        }
    }

    /* 重新开启下一字节的中断接收 */
    uart_start_rx_it(ch);
}

/* 内部辅助函数：解析并执行一行文本指令（在主循环中调用） */
static void parse_and_run_line(UartCmdChannel_t *ch)
{
    char line[CMD_LINE_BUF_SIZE];
    char resp[96];
    char *p;
    ExcavatorCmd_t cmd;

    /* 1. 将缓冲区拷贝到局部数组，并立刻清零释放给中断继续接收下一条 */
    strncpy(line, ch->buf, CMD_LINE_BUF_SIZE - 1U);
    line[CMD_LINE_BUF_SIZE - 1U] = '\0';
    ch->len = 0U;
    ch->line_ready = false;

    /* 2. 统一转大写，避免大小写敏感导致手机蓝牙输错 */
    for (p = line; *p != '\0'; p++)
    {
        *p = (char)toupper((unsigned char)*p);
    }

    /* 3. 跳过行首空白 */
    p = line;
    while (*p == ' ' || *p == '\t')
    {
        p++;
    }
    if (*p == '\0')
    {
        return;
    }

    /* 4. 逐条匹配文本指令并转换为统一结构体 ExcavatorCmd_t */
    if (strcmp(p, "STOP") == 0)
    {
        cmd.type = CMD_STOP_ALL;
        cmd.param1 = 0;
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        uart_send_str(ch->huart, "OK STOP\r\n");
    }
    else if (strcmp(p, "BRAKE") == 0)
    {
        cmd.type = CMD_BRAKE_ALL;
        cmd.param1 = 0;
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        uart_send_str(ch->huart, "OK BRAKE\r\n");
    }
    else if (strcmp(p, "ENC") == 0)
    {
        int32_t left_cnt  = TrackMotor_GetLeftTotalCount();
        int32_t right_cnt = TrackMotor_GetRightTotalCount();
        snprintf(resp, sizeof(resp), "ENC L=%ld R=%ld\r\n", (long)left_cnt, (long)right_cnt);
        uart_send_str(ch->huart, resp);
    }
    else if (strcmp(p, "HELP") == 0)
    {
        uart_send_str(ch->huart,
                      "Commands: L <spd> | R <spd> | D <thr> <turn> | T <spd> | "
                      "A1/A2/A3 <spd> | STOP | BRAKE | ENC\r\n");
    }
    else if (p[0] == 'L' && (p[1] == ' ' || p[1] == '\t'))
    {
        cmd.type = CMD_SET_LEFT_TRACK;
        cmd.param1 = (int16_t)atoi(p + 2);
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        snprintf(resp, sizeof(resp), "OK L=%d\r\n", TrackMotor_GetLeftSpeed());
        uart_send_str(ch->huart, resp);
    }
    else if (p[0] == 'R' && (p[1] == ' ' || p[1] == '\t'))
    {
        cmd.type = CMD_SET_RIGHT_TRACK;
        cmd.param1 = (int16_t)atoi(p + 2);
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        snprintf(resp, sizeof(resp), "OK R=%d\r\n", TrackMotor_GetRightSpeed());
        uart_send_str(ch->huart, resp);
    }
    else if (p[0] == 'D' && (p[1] == ' ' || p[1] == '\t'))
    {
        char *endptr = NULL;
        long thr  = strtol(p + 2, &endptr, 10);
        long turn = (endptr != NULL) ? strtol(endptr, NULL, 10) : 0;
        cmd.type = CMD_DRIVE_TRACKS;
        cmd.param1 = (int16_t)thr;
        cmd.param2 = (int16_t)turn;
        ExcavatorCmd_Execute(&cmd);
        snprintf(resp, sizeof(resp), "OK D L=%d R=%d\r\n",
                 TrackMotor_GetLeftSpeed(), TrackMotor_GetRightSpeed());
        uart_send_str(ch->huart, resp);
    }
    else if (p[0] == 'T' && (p[1] == ' ' || p[1] == '\t'))
    {
        cmd.type = CMD_SET_TURRET;
        cmd.param1 = (int16_t)atoi(p + 2);
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        snprintf(resp, sizeof(resp), "OK T=%d\r\n", TurretMotor_GetSpeed());
        uart_send_str(ch->huart, resp);
    }
    else if (p[0] == 'A' && p[1] >= '1' && p[1] <= '3' && (p[2] == ' ' || p[2] == '\t'))
    {
        int16_t spd = (int16_t)atoi(p + 3);
        if (p[1] == '1')      cmd.type = CMD_SET_ACTUATOR_1;
        else if (p[1] == '2') cmd.type = CMD_SET_ACTUATOR_2;
        else                  cmd.type = CMD_SET_ACTUATOR_3;
        cmd.param1 = spd;
        cmd.param2 = 0;
        ExcavatorCmd_Execute(&cmd);
        snprintf(resp, sizeof(resp), "OK A%c=%d\r\n", p[1],
                 LinearActuator_GetSpeed((LinearActuatorId_t)(p[1] - '1')));
        uart_send_str(ch->huart, resp);
    }
    else
    {
        uart_send_str(ch->huart, "ERR Unknown cmd (send HELP)\r\n");
    }
}

void ExcavatorCmd_Init(void)
{
    /* 1. 依次初始化所有动力执行器模块 */
    TrackMotor_Init();
    TurretMotor_Init();
    LinearActuator_Init();

    /* 2. 开启 USB 串口 (USART1) 与 蓝牙串口 (USART2) 的单字节中断接收 */
    s_usb_uart.len = 0U;
    s_usb_uart.line_ready = false;
    uart_start_rx_it(&s_usb_uart);

    s_bt_uart.len = 0U;
    s_bt_uart.line_ready = false;
    uart_start_rx_it(&s_bt_uart);

    uart_send_str(s_usb_uart.huart, "\r\nExcavator Ready! Send HELP for commands.\r\n");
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

void ExcavatorCmd_Poll(void)
{
    if (s_usb_uart.line_ready)
    {
        parse_and_run_line(&s_usb_uart);
    }

    if (s_bt_uart.line_ready)
    {
        parse_and_run_line(&s_bt_uart);
    }
}

/* ============================================================================
 * STM32 HAL 库串口中断回调函数（覆写 __weak 弱定义）
 * 当 USART1 或 USART2 每收到 1 个字节时，硬件自动触发中断并最终调用此函数。
 * ============================================================================ */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uart_isr_push_byte(&s_usb_uart);
    }
    else if (huart->Instance == USART2)
    {
        uart_isr_push_byte(&s_bt_uart);
    }
}

/**
 * @brief 串口硬件错误回调（例如蓝牙通信受干扰产生帧错误/溢出错误时自动恢复接收）
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        s_usb_uart.len = 0U;
        uart_start_rx_it(&s_usb_uart);
    }
    else if (huart->Instance == USART2)
    {
        s_bt_uart.len = 0U;
        uart_start_rx_it(&s_bt_uart);
    }
}
