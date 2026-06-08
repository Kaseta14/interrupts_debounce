#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "TASK_3_STATE";
#define BUTTON_GPIO_PIN    GPIO_NUM_9

static SemaphoreHandle_t button_semaphore = NULL;
static uint32_t click_counter = 0;

// Обробник переривання (ISR)
static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(button_semaphore, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// Фонова таска FreeRTOS для перевірки рівнів піна
void button_state_debounce_task(void *pvParameters)
{
    while (1) {
        if (xSemaphoreTake(button_semaphore, portMAX_DELAY) == pdTRUE) {
            
            // ПЕРЕВІРКА 1: Чи кнопка зараз у стані натискання (рівень 0)?
            if (gpio_get_level(BUTTON_GPIO_PIN) == 0) {
                
                // Засинаємо на 20 мс, щоб контакти фізично заспокоїлися
                vTaskDelay(pdMS_TO_TICKS(20));
                
                // ПЕРЕВІРКА 2: Чи після паузи рівень ЗАЛИШИВСЯ стабільним нулем?
                if (gpio_get_level(BUTTON_GPIO_PIN) == 0) {
                    click_counter++;
                    ESP_LOGI(TAG, "Кнопку натиснуто (State-based)! Лічильник: %lu", click_counter);
                }
            }
        }
    }
}

void start_task_3(void)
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

    xTaskCreate(button_state_debounce_task, "button_state_task", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "--- Завдання 3 (State-based) запущено ---");
}