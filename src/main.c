#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "main.h"

// === ГОЛОВНИЙ ПЕРЕМИКАЧ ЛАБОРАТОРНОЇ ===
// 1 - Без debounce (Завдання 1)
// 2 - Time-based debounce (Завдання 2)
// 3 - State-based debounce (Завдання 3)
// 4 polling state machine (Завдання 4)
#define LAUNCH_TASK  4

void app_main(void)
{
    #if (LAUNCH_TASK == 1)
        start_task_1();
    #elif (LAUNCH_TASK == 2)
        start_task_2();
    #elif (LAUNCH_TASK == 3)
        start_task_3();
    #elif (LAUNCH_TASK == 4)
        start_task_4();
    #endif
}  