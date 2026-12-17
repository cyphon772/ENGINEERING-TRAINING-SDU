/**
 ******************************************************************************
 * @file    excavator_cmd.h
 * @brief   挖掘机统一控制指令与串口/蓝牙中断接收模块
 *
 * @note    【单片机中断架构说明（给初学者的重点讲解）】
 *          很多初学者会以为“收到蓝牙/遥控指令后，直接在中断函数里控制电机并延时”。
 *          在真正的单片机工程中，中断服务函数 (ISR) 必须遵守【快进快出】原则：
 *            1. 中断里只做最轻量的事：把串口收到的 1 个字节放进缓冲区，遇到换行符
 *               就置位“有新指令到达”的标志位（line_ready = true），立刻退出中断。
 *            2. 主循环 while(1) 里不断调用 `ExcavatorCmd_Poll()`：一旦检测到标志位，
 *               就在主循环中安全地解析指令、调用各动力模块，并回复状态信息。
 *          这样既能实时响应蓝牙/串口数据不丢包，又不会因为中断耗时过长而卡死系统。
 *
 *          【统一控制接口设计】
 *          无论未来指令来自：
 *            - 手机蓝牙（USART2, HC-05, 9600bps）
 *            - 电脑 Type-C 串口助手（USART1, CH340C, 115200bps）
 *            - 2.4GHz PS2 无线手柄（主循环定时轮询）
 *          都可以统一构造 `ExcavatorCmd_t` 并调用 `ExcavatorCmd_Execute()`，
 *          实现“输入源”与“动力执行器”完全解耦！
 *
 *          【串口/蓝牙调试文本指令集（以换行 \n 或回车 \r 结尾）】
 *            L  <速度>        : 左履带调速 (-1000 ~ 1000)
 *            R  <速度>        : 右履带调速 (-1000 ~ 1000)
 *            D  <油门> <转向> : 双履带差速驱动 (-1000 ~ 1000)
 *            T  <速度>        : 云台旋转 (+顺时针 / -逆时针，已自动补偿双齿轮反向)
 *            A1 <速度>        : 电动丝杆1 (+伸出 / -缩回 / 0停止)
 *            A2 <速度>        : 电动丝杆2 (+伸出 / -缩回 / 0停止)
 *            A3 <速度>        : 电动丝杆3 (+伸出 / -缩回 / 0停止)
 *            STOP             : 全部动力元件自由停止
 *            BRAKE            : 全部动力元件电子刹车
 *            ENC              : 查询左右履带编码器累计脉冲数
 *            HELP             : 打印指令帮助
 ******************************************************************************
 */

#ifndef __EXCAVATOR_CMD_H
#define __EXCAVATOR_CMD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 控制指令类型枚举（供蓝牙、串口、未来 PS2 手柄共用）
 */
typedef enum
{
    CMD_STOP_ALL = 0,       /*!< 全部自由停止 */
    CMD_BRAKE_ALL,          /*!< 全部电子刹车 */
    CMD_SET_LEFT_TRACK,     /*!< 单独控制左履带 (param1 = 速度) */
    CMD_SET_RIGHT_TRACK,    /*!< 单独控制右履带 (param1 = 速度) */
    CMD_DRIVE_TRACKS,       /*!< 差速控制双履带 (param1 = 油门, param2 = 转向) */
    CMD_SET_TURRET,         /*!< 控制云台旋转 (param1 = 云台视角速度) */
    CMD_SET_ACTUATOR_1,     /*!< 独立控制丝杆 1 (param1 = 速度) */
    CMD_SET_ACTUATOR_2,     /*!< 独立控制丝杆 2 (param1 = 速度) */
    CMD_SET_ACTUATOR_3      /*!< 独立控制丝杆 3 (param1 = 速度) */
} ExcavatorCmdType_t;

/**
 * @brief 统一控制指令数据包
 */
typedef struct
{
    ExcavatorCmdType_t type;   /*!< 指令类型 */
    int16_t            param1; /*!< 主参数（速度或油门，范围 -1000 ~ +1000） */
    int16_t            param2; /*!< 副参数（仅差速模式用作转向分量，其余填 0） */
} ExcavatorCmd_t;

/**
 * @brief 初始化所有动力模块并启动 USART1（USB串口）和 USART2（HC-05蓝牙）中断接收
 */
void ExcavatorCmd_Init(void);

/**
 * @brief 执行一条结构化控制指令（蓝牙、串口、PS2 手柄都可直接调用本接口）
 * @param cmd 指向指令结构体的指针
 */
void ExcavatorCmd_Execute(const ExcavatorCmd_t *cmd);

/**
 * @brief 一键停止所有动力元件（安全急停入口）
 */
void ExcavatorCmd_EmergencyStop(void);

/**
 * @brief 在主循环 while(1) 中周期调用，用于处理中断接收完成的串口/蓝牙指令
 */
void ExcavatorCmd_Poll(void);

#ifdef __cplusplus
}
#endif

#endif /* __EXCAVATOR_CMD_H */
