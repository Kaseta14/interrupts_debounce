#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "TASK_4_POLLING";
#define BUTTON_GPIO_PIN    GPIO_NUM_9

// 1. Оголошуємо перелік станів для нашої машини
typedef enum {
    STATE_IDLE,
    STATE_DEBOUNCE,
    STATE_PRESSED,
    STATE_RELEASE
} button_state_t;

static uint32_t click_counter = 0;

// 2. Фонова таска, яка працює БЕЗ переривань
void button_polling_task(void *pvParameters)
{
    // Початковий стан машини — очікування
    button_state_t current_state = STATE_IDLE;
    
    // Лічильник для підтвердження стабільності сигналу всередині станів
    uint8_t stability_samples = 0; 

    while (1) {
        // Зчитуємо фізичний стан піна прямо зараз
        int pin_level = gpio_get_level(BUTTON_GPIO_PIN);

        // Головний комутатор станів
        switch (current_state) {
            
            case STATE_IDLE:
                if (pin_level == 0) {
                    // Помітили перший спад напруги! 
                    // Переходимо в режим перевірки брязкіту
                    current_state = STATE_DEBOUNCE;
                    stability_samples = 0;
                }
                break;

            case STATE_DEBOUNCE:
                if (pin_level == 0) {
                    stability_samples++;
                    // Якщо кнопку утримують натиснутою 2 цикли підряд (наприклад, 20 мс)
                    if (stability_samples >= 2) {
                        click_counter++;
                        ESP_LOGI(TAG, "Кнопку натиснуто (Polling FSM)! Лічильник: %lu", click_counter);
                        current_state = STATE_PRESSED; // Стан підтверджено
                    }
                } else {
                    // Якщо сигнал знову став 1 — це був випадковий брязкіт. Повертаємось назад.
                    current_state = STATE_IDLE;
                }
                break;

            case STATE_PRESSED:
                if (pin_level == 1) {
                    // Користувач почав відпускати кнопку
                    current_state = STATE_RELEASE;
                    stability_samples = 0;
                }
                break;

            case STATE_RELEASE:
                if (pin_level == 1) {
                    stability_samples++;
                    // Якщо рівень 1 тримається стабільно 2 цикли підряд — кнопка повністю заспокоїлася
                    if (stability_samples >= 2) {
                        current_state = STATE_IDLE; // Повертаємося на старт
                    }
                } else {
                    // Якщо під час розмикання контакти знову мікро-замкнулися в 0 — залишаємось у pressed
                    current_state = STATE_PRESSED;
                }
                break;
        }

        // Опитуємо кнопку кожні 10 мс (період кроку нашого автомата)
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void start_task_4(void)
{
    // Налаштовуємо GPIO як звичайний вхід, БЕЗ ЖОДНИХ переривань (intr_type = GPIO_INTR_DISABLE)
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE // Переривання повністю вимкнені!
    };
    gpio_config(&io_conf);

    // Створюємо таску опитування у FreeRTOS
    xTaskCreate(button_polling_task, "button_polling_task", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "--- Завдання 4 (Polling FSM) запущено ---");
}