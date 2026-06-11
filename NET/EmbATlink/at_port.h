#ifndef AT_PORT_H
#define AT_PORT_H

#include "stm32f10x.h"

/* LUN: Logical Unit Number. Only one ESP8266 module, so only LUN 0 is used */
#define AT_LUN_MAX              1
#define AT_LUN_ESP8266          0

#define AT_RECV_BUFFER_SIZE     512
#define AT_SEND_BUFFER_SIZE     256

/* ---- AT Command ID table ---- */
typedef enum {
    AT_CMD_DEFAULT = 0,
    ESP_AT,
    ESP_RST,
    ESP_RESTORE,
    ESP_ATE,
    ESP_WIFI_SET_MODE,
    ESP_WIFI_CONNECT,
    ESP_MQTT_SET_INFO,
    ESP_MQTT_CONNECT,
    ESP_MQTT_SUBSCRIBE,
    ESP_MQTT_PUBLISH_RAW,
    ESP_MQTT_PUBLISH_DATA,
    AT_CMD_LAST
} at_cmd_id_e;

/* ---- AT Passive Monitor Key ID ---- */
typedef enum {
    AT_MONITOR_DEFAULT = 0,
    ESP_MQTT_RECV_DATA,
    AT_MONITOR_LAST
} at_monitor_id_e;

/* ---- AT Command Config ---- */
typedef struct {
    const char *cmd_str;
    const char *expected_rsp;
    uint8_t     send_count;
    uint16_t    check_interval_ms;
    uint16_t    recv_timeout_ms;
} at_cmd_config_t;

/* ---- SPL port functions ---- */
void     at_port_init(uint8_t lun);
void     at_port_uart_transmit(uint8_t lun, const char *buf, uint16_t len);
void     at_port_delay_ms(uint32_t xms);
uint32_t at_port_get_tick_ms(void);
void     at_port_enter_critical(uint8_t lun);
void     at_port_exit_critical(uint8_t lun);

#endif
