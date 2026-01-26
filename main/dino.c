#include <stdio.h>

#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"

#define BUTTON_UP_GPIO    2
#define BUTTON_DOWN_GPIO  3


const char *TAG = "Dino";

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

void app_main(void) {
    ESP_ERROR_CHECK(init_buttons());
    gpio_dump_io_configuration(stdout, (1 << BUTTON_UP_GPIO) | (1 << BUTTON_DOWN_GPIO));

    int up_state = gpio_get_level(BUTTON_UP_GPIO);
    int down_state = gpio_get_level(BUTTON_DOWN_GPIO);
    for (;;) {
        up_state = gpio_get_level(BUTTON_UP_GPIO);
        down_state = gpio_get_level(BUTTON_DOWN_GPIO);
        if (!up_state) {
            printf("up\n");
        }
        if (!down_state) {
            printf("down\n");
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }


}
