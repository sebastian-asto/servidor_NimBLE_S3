#include <stdio.h>
#include <string.h>

#include "esp_log.h"

// NimBLE núcleo
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

// NimBLE host
#include "host/ble_hs.h"
#include "host/ble_uuid.h"

// GAP / GATT
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

// Módulo del contador
#include "modules/counter.h"

static const char *TAG = "BLE_CONN";

/* ============================================================
   UUIDs de 128 bits (Little Endian para NimBLE)
   Servicio:       12345678-1234-5678-1234-56789ABCDEF0
   Característica: 12345678-1234-5678-1234-56789ABCDEF1
   ============================================================ */

static const ble_uuid128_t UUID_SERVICIO_CONTADOR =
    BLE_UUID128_INIT(
        0xF0, 0xDE, 0xBC, 0x9A, 0x78, 0x56, 0x34, 0x12,
        0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
    );

static const ble_uuid128_t UUID_CARACTERISTICA_CONTADOR =
    BLE_UUID128_INIT(
        0xF1, 0xDE, 0xBC, 0x9A, 0x78, 0x56, 0x34, 0x12,
        0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
    );

/* ============================================================
   Callback de lectura/escritura de la característica
   ============================================================ */
static int manejador_contador(uint16_t conn_handle,
                              uint16_t attr_handle,
                              struct ble_gatt_access_ctxt *ctxt,
                              void *arg)
{
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint16_t valor = counter_get_contador();
        ESP_LOGI(TAG, "Lectura BLE → %u", valor);

        int rc = os_mbuf_append(ctxt->om, &valor, sizeof(valor));
        return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }

    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        if (ctxt->om->om_len != sizeof(uint16_t)) {
            ESP_LOGW(TAG, "Longitud inválida en escritura (%d)", ctxt->om->om_len);
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }

        uint16_t nuevo = 0;
        memcpy(&nuevo, ctxt->om->om_data, sizeof(uint16_t));

        ESP_LOGI(TAG, "Escritura BLE → %u", nuevo);
        counter_set_contador(nuevo);
        return 0;
    }

    return BLE_ATT_ERR_UNLIKELY;
}

/* ============================================================
   Definición del Servicio GATT
   ============================================================ */
static const struct ble_gatt_svc_def gatt_svcs[] = {

    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &UUID_SERVICIO_CONTADOR.u,

        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &UUID_CARACTERISTICA_CONTADOR.u,
                .access_cb = manejador_contador,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {0}
        }
    },

    {0}
};

/* ============================================================
   Callback cuando NimBLE está sincronizado
   (se llama DESPUÉS de que el host BLE está listo)
   ============================================================ */
static void on_sync(void)
{
    ESP_LOGI(TAG, "BLE sincronizado correctamente");

    // 1) Inicializar servicios GAP y GATT por defecto
    ble_svc_gap_init();
    ble_svc_gatt_init();

    // 2) Registrar servicios propios
    int rc = ble_gatts_count_cfg(gatt_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_count_cfg falló (%d)", rc);
        return;
    }

    rc = ble_gatts_add_svcs(gatt_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_add_svcs falló (%d)", rc);
        return;
    }

    // 3) Preparar advertising
    uint8_t addr_type;
    rc = ble_hs_id_infer_auto(0, &addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_hs_id_infer_auto falló (%d)", rc);
        return;
    }

    struct ble_hs_adv_fields fields = {0};
    fields.name = (uint8_t *)"ESP32-CONTADOR";
    fields.name_len = strlen("ESP32-CONTADOR");
    fields.name_is_complete = 1;

    rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_set_fields falló (%d)", rc);
        return;
    }

    // 4) Iniciar advertising
    struct ble_gap_adv_params adv = {0};
    adv.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv.disc_mode = BLE_GAP_DISC_MODE_GEN;

    rc = ble_gap_adv_start(addr_type, NULL, BLE_HS_FOREVER, &adv, NULL, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_start falló (%d)", rc);
        return;
    }

    ESP_LOGI(TAG, "Advertising iniciado");
}

/* ============================================================
   Tarea del Host NimBLE
   ============================================================ */
static void tarea_host_ble(void *param)
{
    nimble_port_run();                 // Loop NimBLE
    nimble_port_freertos_deinit();     // Nunca retorna
}

/* ============================================================
   Inicialización BLE (compatible ESP-IDF 5.5.1 + NimBLE)
   ============================================================ */
void ble_init(void)
{
    ESP_LOGI(TAG, "Inicializando BLE...");

    // 1) Inicializar host NimBLE
    int rc = nimble_port_init();
    if (rc != 0) {
        ESP_LOGE(TAG, "nimble_port_init falló (%d)", rc);
        return;
    }

    // 2) Registrar callback de sincronización
    ble_hs_cfg.sync_cb = on_sync;

    // 3) Crear tarea NimBLE
    nimble_port_freertos_init(tarea_host_ble);
}
