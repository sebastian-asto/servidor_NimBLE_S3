#include <string.h>
#include "esp_log.h"
#include "nvs_flash.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#include "connectivity/ble_conn.h"
#include "modules/counter.h"

static const char *TAG = "BLE_CONN";

/* ============================================================
   UUIDs de 128 bits personalizados (invertidos para NimBLE)
   Servicio: B2BBC642-46DA-11ED-B878-0242AC120002
   Característica: C9AF9C76-46DE-11ED-B878-0242AC120002
   ============================================================ */

static const ble_uuid128_t UUID_SERVICIO = BLE_UUID128_INIT(
    0x02, 0x00, 0x12, 0xAC, 0x42, 0x02, 0x78, 0xB8,
    0xED, 0x11, 0xDA, 0x46, 0x42, 0xC6, 0xBB, 0xB2
);

static const ble_uuid128_t UUID_CARACTERISTICA_CONTADOR = BLE_UUID128_INIT(
    0xF1, 0xDE, 0xBC, 0x9A, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
);


//=========================================================================
// identificadores y varibles 
//======================================================================
static uint16_t chr_handle;  //Identificador de la conexión BLE
static uint16_t value_contador; //valor del contador
//=========================================================================
// callbacks -> READ / WRITE
//======================================================================
static int gatt_cb(uint16_t conn_handle, uint16_t attr_handle,struct ble_gatt_access_ctxt *ctxt, void *arg){

    if(attr_handle != chr_handle) return BLE_ATT_ERR_UNLIKELY;

    switch(ctxt->op){
        
        case ble_gatt_access_OP_READ_CHR:
            ESP_LOGI(TAG,"📖 READ solicitado");
            value_contador = counter_get_contador();
            return os_mbuf_append(ctxt->om, &value_contador, sizeof(value_contador));
        
        case BLE_GATT_ACCESS_OP_WRITE_CHR:
            ESP_LOGI(TAG,"WRITE Recibido (%d bytes)",ctxt->om->om_len);
            ble_hs_mbuf_to_flat(ctxt->om,value_contador,sizeof(value_contador),NULL);
            ESP_LOGI("TAG", "Nuevo valor escrito = %d (bytes: %02X %02X)",value_contador,((uint8_t*)&value_contador)[0],((uint8_t*)&value_contador)[1]);
            
            counter_set_contador(value_contador);
            return 0;

        default :
            return BLE_ATT_ERR_UNLIKELY;
    }
    
}

//========================================================
// Definicion de Servicio con la caracteristica contador 
/*
SERVICIO (UUID 128 bits)
│
├── CARACTERÍSTICA (UUID 128 bits)
│     ├── READ   → permitido
│     ├── WRITE  → permitido
│     └── NOTIFY → permitido
│
└── callback gatt_cb() cuando el cliente interactúa

*/
//====================================================

static const struct ble_gatt_svc_def gatt_svcs[] = {

    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &UUID_SERVICIO.u,

        .characteristics = (struct ble_gatt_chr_def[])
        {
            {
                .uuid = &CHAR_UUID.u,
                .access_cb = gatt_cb,
                .val_handle = &chr_handle,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_NOTIFY,
            },

            {0}

        },
    },

    {0}

};

//====================================================
// Eventos GAP (conexion ,desconeccion, suscripcion)
//====================================================

static int gap_event(struct ble_gap_event *event, void *arg){

    switch (event->type){
        case BLE_GAP_EVENT_CONNECT:
            ESP_LOGI(TAG,"🔗 Cliente conectado!");
            



    }
}
