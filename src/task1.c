#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "TASK_1_BASE";
#define BUTTON_GPIO_PIN    GPIO_NUM_9

static volatile uint32_t interrupt_counter = 0;

// Обробник переривання (ISR) - просто інкрементує лічильник
static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    interrupt_counter++;
}

void start_task_1(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,    // Зовнішня підтяжка кнопки
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE         // Переривання на FALLING (спад)
    };
    gpio_config(&io_conf);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO_PIN, gpio_isr_handler, NULL);

    ESP_LOGI(TAG, "--- Завдання 1 (Без debounce) запущено ---");

    uint32_t last_logged_count = 0;

    while (1) {
        if (interrupt_counter != last_logged_count) {
            last_logged_count = interrupt_counter;
            ESP_LOGI(TAG, "Кількість переривань: %lu", last_logged_count);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}