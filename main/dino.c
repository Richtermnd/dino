#include <stdio.h>

#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_lcd_io_i2c.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"


#include "game.h"

#define BITMAP_IMPLEMENTATION
#include "bitmap.h"

#define BUTTON_UP_GPIO    2
#define BUTTON_DOWN_GPIO  3

#define SCK_PIN 4
#define SDA_PIN 8
#define SCL_PIN 9
#define I2C_PORT 0

#define SSD1306_ADDRESS 0x3C
#define CLOCK_FREQ (400*1000)
#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64

static const char *TAG = "Dino";

esp_err_t init_buttons() {
    // for both buttons
    gpio_config_t button_config = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };

    button_config.pin_bit_mask = (1 << BUTTON_UP_GPIO);
    ESP_RETURN_ON_ERROR(gpio_config(&button_config), TAG, "failed to init UP button");

    button_config.pin_bit_mask = (1 << BUTTON_DOWN_GPIO);
    ESP_RETURN_ON_ERROR(gpio_config(&button_config), TAG, "failed to init DOWN button");
    return ESP_OK;
}

esp_err_t init_ssd1306(esp_lcd_panel_handle_t *out_panel) {
    i2c_master_bus_config_t master_config = {
        .clk_source = SCK_PIN,
        .i2c_port = I2C_PORT,
        .scl_io_num = SCL_PIN,
        .sda_io_num = SDA_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus_handle = NULL;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&master_config, &bus_handle), TAG, "failed to create a i2c master bus");

    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t io_config = {
        .dev_addr = SSD1306_ADDRESS,
        .scl_speed_hz = CLOCK_FREQ,
        .control_phase_bytes = 1, // refer to LCD spec
        .dc_bit_offset = 6,       // refer to LCD spec
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus_handle, &io_config, &io_handle));

    esp_lcd_panel_dev_config_t panel_config = {
        .bits_per_pixel = 1,
        .reset_gpio_num = -1,
    };
    esp_lcd_panel_ssd1306_config_t ssd1306_config = {
        .height = DISPLAY_HEIGHT,
    };
    panel_config.vendor_config = &ssd1306_config;
    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io_handle, &panel_config, out_panel));

    return ESP_OK;
}

static uint8_t pixels[(DISPLAY_WIDTH * DISPLAY_HEIGHT) / 8] = {0};
bitmap_t display = {};

void app_main(void) {
    ESP_ERROR_CHECK(init_buttons());
    gpio_dump_io_configuration(stdout, (1 << BUTTON_UP_GPIO) | (1 << BUTTON_DOWN_GPIO));
    esp_lcd_panel_handle_t panel;
    ESP_ERROR_CHECK(init_ssd1306(&panel));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, 1));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, 1, 1));


	game_init();
    display = bitmap_ssd1306(DISPLAY_WIDTH, DISPLAY_HEIGHT, pixels);
    int up_state = gpio_get_level(BUTTON_UP_GPIO);
    int down_state = gpio_get_level(BUTTON_DOWN_GPIO);
	uint32_t buttons;
    for (;;) {
		buttons = 0;
        up_state = gpio_get_level(BUTTON_UP_GPIO);
        down_state = gpio_get_level(BUTTON_DOWN_GPIO);
        if (!up_state) {
			buttons |= (1 << UP);
            printf("up\n");
        }
        if (!down_state) {
			buttons |= (1 << DOWN);
            printf("down\n");
        }
		// printf("%ld\n", buttons);

		game_update(buttons);
		game_render(display);
		esp_lcd_panel_draw_bitmap(panel, 0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, pixels);
        vTaskDelay(pdMS_TO_TICKS(1000 / 30));
    }
}
