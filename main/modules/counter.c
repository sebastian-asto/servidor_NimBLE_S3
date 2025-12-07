#include <stdio.h>
#include <stdlib.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_system.h>
#include <esp_log.h>
#include <nvs_flash.h>
#include <nvs.h>

#include "modules/counter.h"

static const char *TAG = "counter_module";

static uint16_t contador = 0;


static void save_counter_to_nvs() {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &nvs_handle);
    if (err == ESP_OK) {
        nvs_set_u16(nvs_handle,"counter", contador);
        nvs_commit(nvs_handle);
        nvs_close(nvs_handle);
    } else {
        ESP_LOGI(TAG, "Error al abrir la memoria NVS");
    }
}

static void read_counter_from_nvs() {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &nvs_handle);
    if (err == ESP_OK) {
        uint16_t value = 0;
        err = nvs_get_u16(nvs_handle, "counter", &value);
        if (err == ESP_OK) {
            contador = value;
        } else {
            ESP_LOGI(TAG, "Error al leer el contador de NVS, inicializando a 0");
            contador = 0;
        }
        nvs_close(nvs_handle);
    } else {
        ESP_LOGI(TAG, "Error al abrir la memoria NVS, inicializando contador a 0");
        contador = 0;
    }
}


//getters y setters
uint16_t counter_get_contador() {
    return contador;
}

void counter_set_contador(uint16_t value) { 
    contador = value;
    save_counter_to_nvs();
}



void counter_task(void *arg) {

    read_counter_from_nvs();
    
    while (1) {
        ESP_LOGI(TAG, "Counter: %d", contador);
        vTaskDelay(pdMS_TO_TICKS(5000)); 
    }
}