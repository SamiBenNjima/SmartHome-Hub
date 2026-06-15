/*
 * main.c — point d'entrée du firmware SmartHome Hub.
 *
 * Sprint 0 (référence) : initialise le système et démarre une tâche FreeRTOS
 * de heartbeat qui fait clignoter la LED embarquée et journalise l'uptime.
 * Le but est de valider la chaîne de compilation (ESP-IDF) et le boot QEMU
 * en CI. Les tâches métier (capteurs, relais, MQTT, watchdog) seront ajoutées
 * à partir du Sprint 1 — voir plan.md.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#include "app_config.h"

static const char *TAG = "smarthome";

/* Tâche de heartbeat : clignote la LED et trace la vivacité du système. */
static void heartbeat_task(void *arg)
{
    gpio_reset_pin(APP_HEARTBEAT_GPIO);
    gpio_set_direction(APP_HEARTBEAT_GPIO, GPIO_MODE_OUTPUT);

    bool level = false;
    TickType_t last_wake = xTaskGetTickCount();

    while (true) {
        level = !level;
        gpio_set_level(APP_HEARTBEAT_GPIO, level);

        if (level) {
            ESP_LOGI(TAG, "heartbeat alive — uptime=%lu s, free_heap=%lu",
                     (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS / 1000),
                     (unsigned long)esp_get_free_heap_size());
        }

        /* Période fixe de 1 s, déterministe (vTaskDelayUntil). */
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "SmartHome Hub — node '%s' booting (Sprint 0 skeleton)", APP_NODE_ID);

    BaseType_t ok = xTaskCreate(heartbeat_task, "heartbeat",
                                2048, NULL, APP_PRIO_WATCHDOG, NULL);
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "failed to create heartbeat task");
        return;
    }

    ESP_LOGI(TAG, "init done — scheduler running");
}
