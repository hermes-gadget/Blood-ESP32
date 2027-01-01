// Platform shim only: the heap arithmetic lives in main.blood (std.buf<i32>, --opt 0).
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern int blood_heap_sum(int n);

void app_main(void)
{
    volatile int n = 50;
    printf("blood_heap_sum(%d) = %d\n", (int)n, blood_heap_sum(n));
    fflush(stdout);
    vTaskDelay(pdMS_TO_TICKS(200));
}
