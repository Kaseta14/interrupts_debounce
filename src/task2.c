#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h" // Для роботи esp_timer_get_time()

static const char *TAG = "TASK_2_TIME";
#define BUTTON_GPIO_PIN    GPIO_NUM_9

static SemaphoreHandle_t button_semaphore = NULL;
static uint32_t click_counter = 0;

// Обробник переривання (ISR) - дає талончик тасці
static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(button_semaphore, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// Фонова таска FreeRTOS для фільтрації за часом
void button_time_debounce_task(void *pvParameters)
{
    int64_t last_valid_time = 0;

    while (1) {
        // Чекаємо на семафор від переривання вічно
        if (xSemaphoreTake(button_semaphore, portMAX_DELAY) == pdTRUE) {
            int64_t current_time = esp_timer_get_time();

            // Перевірка: чи пройшло 50 мс (50 000 мікросекунд)
            if ((current_time - last_valid_time) > 50000) {
                click_counter++;
                ESP_LOGI(TAG, "Кнопку натиснуто (Time-based)! Лічильник: %lu", click_counter);
                last_valid_time = current_time;
            } else {
                ESP_LOGD(TAG, "Брязкіт проігноровано за часом");
            }
        }
    }
}

void start_task_2(void)
{
    button_semaphore = xSemaphoreCreateBinary();

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&io_conf);
    
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO_PIN, gpio_isr_handler, NULL);

    // Створюємо таску у FreeRTOS з пріоритетом 1
    xTaskCreate(button_time_debounce_task, "button_time_task", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "--- Завдання 2 (Time-based) запущено ---");
}