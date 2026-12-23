/**
 ******************************************************************************
 * @file    ps2_controller.c
 * @brief   2.4GHz 无线 PS2 手柄软件模拟 SPI 驱动实现（STM32F103C8T6 版）
 ******************************************************************************
 */

#include "ps2_controller.h"
#include "main.h"

static uint32_t s_last_valid_tick    = 0U;
static bool     s_ever_connected     = false;
static uint32_t s_last_reconfig_tick = 0U;

static void ps2_delay_us(uint32_t us)
{
    volatile uint32_t count = us * 10U;
    while (count > 0U)
    {
        count--;
    }
}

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

static uint8_t ps2_xfer_byte(uint8_t tx_byte)
{
    uint8_t rx_byte = 0U;

    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
        ps2_cmd_bit(((tx_byte >> bit) & 0x01U) != 0U);
        ps2_clk_low();
        ps2_delay_us(4U);

        if (ps2_read_dat())
        {
            rx_byte |= (uint8_t)(1U << bit);
        }

        ps2_clk_high();
        ps2_delay_us(4U);
    }

    ps2_delay_us(12U);
    return rx_byte;
}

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

    bool packet_ok = (rx[2] == 0x5AU) && (rx[1] == 0x73U || rx[1] == 0x41U);

    if (packet_ok)
    {
        s_last_valid_tick = now;
        s_ever_connected  = true;

        state->connected   = true;
        state->mode_id     = rx[1];
        state->analog_mode = (rx[1] == 0x73U);

        /* 山寨手柄掉回绿灯数字模式时，每秒自动尝试切回红灯模拟模式 */
        if (!state->analog_mode && ((now - s_last_reconfig_tick) >= 1000U))
        {
            s_last_reconfig_tick = now;
            ps2_configure_analog_mode();
        }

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
