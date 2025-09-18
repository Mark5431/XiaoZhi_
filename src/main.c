#/**
 * @file main.c
 * @brief ESP32-S3-CAM LED Blink Example (ESP-IDF)
 *
 * This example blinks the onboard LED on the ESP32-S3-CAM board.
 *
 * Hardware setup:
 * - Uses onboard LED connected to GPIO33
 * - No external connections needed
 *
 * Note:
 * - The ESP32-S3-CAM has an onboard LED on GPIO33 (active low)
 *
 * @author Lim Kai Zhe
 * @date 2025-09-10
 */

// Standard headers
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define BLINK_GPIO 33  /**< Onboard LED GPIO for ESP32-S3-CAM */

/**
 * @brief Main application entry point.
 *
 * Configures the LED GPIO and blinks the LED at 500ms intervals.
 */
void app_main() {
    printf("ESP32-S3-CAM LED Blink Starting...\n");
    
    // Configure the GPIO pin for output
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BLINK_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        printf("GPIO config failed: %s\n", esp_err_to_name(ret));
        return;
    }

    printf("GPIO %d configured successfully\n", BLINK_GPIO);

    while (1) {
        // Turn the LED on (active low: set to 0)
        gpio_set_level(BLINK_GPIO, 0);
        printf("LED ON\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // Turn the LED off (active low: set to 1)
        gpio_set_level(BLINK_GPIO, 1);
        printf("LED OFF\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}