/**
 ******************************************************************************
 * @file    ps2_controller.c
 * @brief   2.4GHz 无线 PS2 手柄软件模拟 SPI 驱动实现
 ******************************************************************************
 */

#include "ps2_controller.h"
#include "main.h"

/* 最近一次收到合法 PS2 数据包的时间戳（毫秒） */
static uint32_t s_last_valid_tick = 0U;
static bool     s_ever_connected  = false;
static uint32_t s_last_reconfig_tick = 0U;

/**
 * @brief 粗略微秒级延时（基于 72MHz Cortex-M3 主频）
 * @note  用于产生约 125~200kHz 的 PS2 SPI 时钟，稳定兼容各类山寨接收器。
 */
static void ps2_delay_us(uint32_t us)
{
    /* 72MHz 下每次空循环约 6~8 个时钟周期，约 10 次循环 ≈ 1us */
    volatile uint32_t count = us * 10U;
    while (count > 0U)
    {
        count--;
    }
}

/* 底层引脚操作宏 */
static inline void ps2_cs_low(void)   { HAL_GPIO_WritePin(PS2_CS_GPIO_Port,  PS2_CS_Pin,  GPIO_PIN_RESET); }
static inline void ps2_cs_high(void)  { HAL_GPIO_WritePin(PS2_CS_GPIO_Port,  PS2_CS_Pin,  GPIO_PIN_SET);   }
static inline void ps2_clk_low(void)  { HAL_GPIO_WritePin(PS2_CLK_GPIO_Port, PS2_CLK_Pin, GPIO_PIN_RESET); }
static inline void ps2_clk_high(void) { HAL_GPIO_WritePin(PS2_CLK_GPIO_Port, PS2_CLK_Pin, GPIO_PIN_SET);   }
static inline void ps2_cmd_bit(bool b)
{
    HAL_GPIO_WritePin(PS2_CMD_GPIO_Port, PS2_CMD_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
static inline bool ps2_read_dat(void)
{
    return (HAL_GPIO_ReadPin(PS2_DAT_GPIO_Port, PS2_DAT_Pin) == GPIO_PIN_SET);
}

/**
 * @brief 软件 SPI 收发 1 个字节（LSB 低位先行）
 */
static uint8_t ps2_xfer_byte(uint8_t tx_byte)
{
    uint8_t rx_byte = 0U;

    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
        /* 1. 先准备好 CMD 数据位 */
        ps2_cmd_bit(((tx_byte >> bit) & 0x01U) != 0U);

        /* 2. CLK 拉低（下降沿），保持半个时钟周期 */
        ps2_clk_low();
        ps2_delay_us(4U);

        /* 3. 读取 DAT 线状态 */
        if (ps2_read_dat())
        {
            rx_byte |= (uint8_t)(1U << bit);
        }

        /* 4. CLK 拉高（上升沿），保持半个时钟周期 */
        ps2_clk_high();
        ps2_delay_us(4U);
    }

    /* 字节间小间隔，防止山寨 PS2 接收器来不及响应 */
    ps2_delay_us(12U);
    return rx_byte;
}

/**
 * @brief 发送一帧 PS2 命令包
 */
static void ps2_send_packet(const uint8_t *tx, uint8_t *rx, uint8_t len)
{
    ps2_cs_low();
    ps2_delay_us(15U);

    for (uint8_t i = 0U; i < len; i++)
    {
        uint8_t r = ps2_xfer_byte(tx[i]);
        if (rx != NULL)
        {
            rx[i] = r;
        }
    }

    ps2_cs_high();
    ps2_delay_us(15U);
}

/**
 * @brief 尝试配置手柄进入模拟模式（红灯模式 0x73）并锁定模式键
 */
static void ps2_configure_analog_mode(void)
{
    static const uint8_t cmd_enter_cfg[]  = { 0x01, 0x43, 0x00, 0x01, 0x00 };
    static const uint8_t cmd_set_analog[] = { 0x01, 0x44, 0x00, 0x01, 0x03, 0x00, 0x00, 0x00, 0x00 };
    static const uint8_t cmd_exit_cfg[]   = { 0x01, 0x43, 0x00, 0x00, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A };

    ps2_send_packet(cmd_enter_cfg,  NULL, sizeof(cmd_enter_cfg));
    HAL_Delay(2U);
    ps2_send_packet(cmd_set_analog, NULL, sizeof(cmd_set_analog));
    HAL_Delay(2U);
    ps2_send_packet(cmd_exit_cfg,   NULL, sizeof(cmd_exit_cfg));
    HAL_Delay(2U);
}

/**
 * @brief 将原始摇杆值 (0~255, 中心 128) 转换为带死区的 [-1000, +1000] 线性分量
 */
static int16_t normalize_stick(uint8_t raw)
{
    int32_t offset = (int32_t)raw - 128;

    if (offset > -PS2_STICK_DEADZONE && offset < PS2_STICK_DEADZONE)
    {
        return 0;
    }

    if (offset > 0)
    {
        int32_t span = 127 - PS2_STICK_DEADZONE;
        int32_t val  = ((offset - PS2_STICK_DEADZONE) * 1000) / span;
        return (val > 1000) ? 1000 : (int16_t)val;
    }
    else
    {
        int32_t span = 128 - PS2_STICK_DEADZONE;
        int32_t val  = ((offset + PS2_STICK_DEADZONE) * 1000) / span;
        return (val < -1000) ? -1000 : (int16_t)val;
    }
}

void PS2_Init(void)
{
    ps2_cs_high();
    ps2_clk_high();
    ps2_cmd_bit(false);
    HAL_Delay(20U);

    ps2_configure_analog_mode();

    s_last_valid_tick    = 0U;
    s_ever_connected     = false;
    s_last_reconfig_tick = HAL_GetTick();
}

bool PS2_Poll(PS2_State_t *state)
{
    static const uint8_t cmd_poll[9] = { 0x01, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    uint8_t rx[9] = {0};
    uint32_t now = HAL_GetTick();

    if (state == NULL)
    {
        return false;
    }

    ps2_send_packet(cmd_poll, rx, 9U);

    /*
     * 合法数据包判定：
     *   rx[2] 必须为 0x5A（PS2 标准握手标志）
     *   rx[1] 必须为 0x73（红灯模拟模式）或 0x41（绿灯数字模式）
     */
    bool packet_ok = (rx[2] == 0x5AU) && (rx[1] == 0x73U || rx[1] == 0x41U);

    if (packet_ok)
    {
        s_last_valid_tick = now;
        s_ever_connected  = true;

        state->connected   = true;
        state->mode_id     = rx[1];
        state->analog_mode = (rx[1] == 0x73U);

        /* 如果山寨手柄掉回绿灯数字模式，每 1 秒尝试自动切回红灯模拟模式 */
        if (!state->analog_mode && ((now - s_last_reconfig_tick) >= 1000U))
        {
            s_last_reconfig_tick = now;
            ps2_configure_analog_mode();
        }

        /* 按键在协议中为低电平有效（0=按下），按位取反后变为 1=按下 */
        uint16_t cur_btns = (uint16_t)(~(((uint16_t)rx[4] << 8) | (uint16_t)rx[3]));
        state->prev_buttons = state->buttons;
        state->buttons      = cur_btns;
        state->pressed_edge = (uint16_t)(cur_btns & (~state->prev_buttons));

        if (state->analog_mode)
        {
            state->raw_rx = rx[5];
            state->raw_ry = rx[6];
            state->raw_lx = rx[7];
            state->raw_ly = rx[8];

            state->rx = normalize_stick(rx[5]);
            state->ry = normalize_stick(rx[6]);
            state->lx = normalize_stick(rx[7]);
            state->ly = normalize_stick(rx[8]);
        }
        else
        {
            /* 数字模式下摇杆置中，避免误动作 */
            state->raw_rx = 128U;
            state->raw_ry = 128U;
            state->raw_lx = 128U;
            state->raw_ly = 128U;
            state->rx = 0;
            state->ry = 0;
            state->lx = 0;
            state->ly = 0;
        }

        return true;
    }

    /* 若从未连上过，或者超时未收到合法包 -> 判定信号丢失并安全清零所有输入 */
    if (!s_ever_connected || ((now - s_last_valid_tick) >= PS2_SIGNAL_LOST_TIMEOUT_MS))
    {
        state->connected    = false;
        state->analog_mode  = false;
        state->mode_id      = rx[1];
        state->prev_buttons = state->buttons;
        state->buttons      = 0U;
        state->pressed_edge = 0U;
        state->lx = 0;
        state->ly = 0;
        state->rx = 0;
        state->ry = 0;
    }

    return false;
}
