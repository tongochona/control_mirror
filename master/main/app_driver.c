#include <stdio.h>
#include "esp_log.h"

#include "app_driver.h"
#include "motor_driver.h"
#include "encoder_driver.h"

#include "ssd1306.h"
#include "fonts.h"

#define TAG "app_driver"

static ky040_handle_t s_enc1 = NULL;
static ky040_handle_t s_enc2 = NULL;


void app_driver_init(void)
{

    ESP_ERROR_CHECK(ky040_install_isr_service_once(0));
    ky040_config_t c1 = {ENC1_CLK_GPIO, ENC1_DT_GPIO, ENC1_SW_GPIO, ENC1_REVERSE_DIR, ENCODER_DEBOUNCE_US, ANGLE_MIN, ANGLE_MAX};
    ky040_config_t c2 = {ENC2_CLK_GPIO, ENC2_DT_GPIO, ENC2_SW_GPIO, ENC2_REVERSE_DIR, ENCODER_DEBOUNCE_US, ANGLE_MIN, ANGLE_MAX};
    ESP_ERROR_CHECK(ky040_create(&c1, &s_enc1));
    ESP_ERROR_CHECK(ky040_create(&c2, &s_enc2));


    ssd1306_i2c_config_t i2c_cfg = {
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .freq_hz = I2C_MASTER_FREQ_HZ,
    };

    SSD1306_Init(&i2c_cfg);
    SSD1306_GotoXY(0, 0);
    SSD1306_Puts("Current:", &Font_11x18, 1);
    SSD1306_GotoXY(0, 30);
    SSD1306_Puts("Desired:", &Font_11x18, 1);
    SSD1306_UpdateScreen();

    
}

uint16_t app_driver_encoder_get_count(int encoder)
{
    if (encoder == DESIRED_ANGLE)
    {
        return ky040_get_angle(s_enc1);
    }
    return ky040_get_angle(s_enc2);
}

esp_err_t app_driver_display_angle(uint8_t current, uint8_t desired)
{
    char snum[5];
    char snum2[5];

    sprintf(snum, "%03d", current);
    sprintf(snum2, "%03d", desired);
    SSD1306_GotoXY(90, 0);
    SSD1306_Puts(snum, &Font_11x18, 1);
    SSD1306_GotoXY(90, 30);
    SSD1306_Puts(snum2, &Font_11x18, 1);
    SSD1306_UpdateScreen();

    return ESP_OK;
}