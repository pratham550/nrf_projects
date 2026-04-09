#include "nrf_drv_twi.h"
#include "app_error.h"
#include "nrf_delay.h"
#include "ssd1305.h"
#include "nrf_drv_twi.h"
#include "nrf_delay.h"
#include "nrf_gpio.h"
#include "app_error.h"
#include <string.h>

#define SSD1305_I2C_ADDRESS 0x3C
#define SSD1305_RESET_PIN   15
#define TWI_SCL_PIN         27
#define TWI_SDA_PIN         26

static const nrf_drv_twi_t m_twi = NRF_DRV_TWI_INSTANCE(0);

extern const uint8_t font5x7[][5]; // You may define this in a separate file if needed

static void ssd1305_reset(void)
{
    nrf_gpio_cfg_output(SSD1305_RESET_PIN);
    nrf_gpio_pin_clear(SSD1305_RESET_PIN);
    nrf_delay_ms(10);
    nrf_gpio_pin_set(SSD1305_RESET_PIN);
    nrf_delay_ms(10);
}

ret_code_t ssd1305_write_command(uint8_t cmd)
{
    uint8_t buffer[2] = {0x00, cmd};  // Command mode
    return nrf_drv_twi_tx(&m_twi, SSD1305_I2C_ADDRESS, buffer, sizeof(buffer), false);
}

static ret_code_t ssd1305_write_data(uint8_t* data, uint16_t len)
{
    static uint8_t buffer[129];
    if (len > 128) return NRF_ERROR_INVALID_LENGTH;

    buffer[0] = 0x40;  // Data mode
    memcpy(&buffer[1], data, len);
    return nrf_drv_twi_tx(&m_twi, SSD1305_I2C_ADDRESS, buffer, len + 1, false);
}

void twi_init(void)
{
    const nrf_drv_twi_config_t config = {
        .scl                = TWI_SCL_PIN,
        .sda                = TWI_SDA_PIN,
        .frequency          = NRF_TWI_FREQ_400K,
        .interrupt_priority = APP_IRQ_PRIORITY_LOW,
        .clear_bus_init     = false
    };
    APP_ERROR_CHECK(nrf_drv_twi_init(&m_twi, &config, NULL, NULL));
    nrf_drv_twi_enable(&m_twi);
}

void ssd1305_set_cursor(uint8_t column, uint8_t page)
{
    ssd1305_write_command(0xB0 | (page & 0x07));
    ssd1305_write_command(0x00 | (column & 0x0F));
    ssd1305_write_command(0x10 | ((column >> 4) & 0x0F));
}

void ssd1305_init(void)
{
    ssd1305_reset();
    ssd1305_write_command(0xAE);
    ssd1305_write_command(0xD5); ssd1305_write_command(0x80);
    ssd1305_write_command(0xA8); ssd1305_write_command(0x3F);
    ssd1305_write_command(0xD3); ssd1305_write_command(0x00);
    ssd1305_write_command(0x40);
    ssd1305_write_command(0x8D); ssd1305_write_command(0x14);
    ssd1305_write_command(0x20); ssd1305_write_command(0x00);
    ssd1305_write_command(0xA0);
    ssd1305_write_command(0xC0);
    ssd1305_write_command(0xDA); ssd1305_write_command(0x12);
    ssd1305_write_command(0x81); ssd1305_write_command(0xCF);
    ssd1305_write_command(0xD9); ssd1305_write_command(0xF1);
    ssd1305_write_command(0xDB); ssd1305_write_command(0x40);
    ssd1305_write_command(0xA4);
    ssd1305_write_command(0xA6);
    ssd1305_write_command(0xAF);
}

void ssd1305_clear_display(void)
{
    uint8_t zero_buf[128] = {0};
    for (uint8_t page = 0; page < 8; page++) {
        ssd1305_set_cursor(0, page);
        ssd1305_write_data(zero_buf, sizeof(zero_buf));
    }
}

void ssd1305_draw_string(const char* str, uint8_t start_col, uint8_t start_page)
{
    uint8_t col = start_col;
    uint8_t page = start_page;

    while (*str) {
        if (col > 122) { // 128 - 6
            col = 0;
            page++;
            if (page >= 8) break;
        }

        char c = *str++;
        if (c < 0x20 || c > 0x7F) continue;
        const uint8_t *glyph = font5x7[c - 0x20];

        ssd1305_set_cursor(col, page);
        ssd1305_write_data((uint8_t*)glyph, 5);
        uint8_t space = 0x00;
        ssd1305_write_data(&space, 1);

        col += 6;
    }
}

