#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <nvs_flash.h>
#include <nvs.h>

#include "connectivity/ble_conn.h"
#include "modules/counter.h"

static const char *TAG = "MAIN_APP";

void nvs_init(void);

void app_main(void)
{

    ESP_LOGI("MAIN", "NVS inicializado");
    nvs_init();
    // Inicializar BLE
    ble_init();

    xTaskCreate(counter_task, "counter_task", 2048, NULL, 5, NULL);

    // Bucle principal (puedes crear tareas adicionales si es necesario)
    while (1) {
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void nvs_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}