#ifndef SSD1305_H
#define SSD1305_H

#include <stdint.h>
#include "nrf_error.h"
#include "nrf_drv_twi.h"

void twi_init(void);
void ssd1305_init(void);
void ssd1305_clear_display(void);
void ssd1305_draw_string(const char* str, uint8_t start_col, uint8_t start_page);
ret_code_t ssd1305_write_command(uint8_t cmd);

// Display ON/OFF macros
#define ssd1305_display_off()  ssd1305_write_command(0xAE)
#define ssd1305_display_on()   ssd1305_write_command(0xAF)

#endif // SSD1305_H
