// Platform shim: ESP-IDF calls app_main(); the Blood exports do the work.
#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_timer.h"

extern int blood_sum(int n);
extern int blood_fact(int n);
extern int blood_tick_scale(int t);

static int ticks = 0;

static void on_tick(void *arg)
{
    (void)arg;
    ticks++;
    printf("timer tick %d: blood_tick_scale = %d\n", ticks, blood_tick_scale(ticks));
    fflush(stdout);
}

void app_main(void)
{
    if (esp_reset_reason() != ESP_RST_SW) {
        volatile int n1 = 100;
        volatile int n2 = 10;
        esp_timer_handle_t h;

        printf("blood_sum(%d) = %d\n", n1, blood_sum(n1));
        printf("blood_fact(%d) = %d\n", n2, blood_fact(n2));
        fflush(stdout);

        esp_timer_create_args_t args = { .callback = &on_tick, .name = "tick" };
        esp_timer_create(&args, &h);
        esp_timer_start_periodic(h, 250000);   /* 250 ms */
        vTaskDelay(pdMS_TO_TICKS(1000));       /* ~4 ticks */
        esp_timer_stop(h);
        esp_timer_delete(h);

        printf("restarting via esp_restart()\n");
        fflush(stdout);
        vTaskDelay(pdMS_TO_TICKS(50));
        esp_restart();
    }
    printf("second boot after restart: staying up\n");
    fflush(stdout);
}
