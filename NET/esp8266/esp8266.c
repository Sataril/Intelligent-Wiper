/**
 ************************************************************
 * File  : esp8266.c (MQTT AT version)
 * Desc  : ESP8266 driver using built-in MQTT AT commands.
 *         MQTT protocol handled by ESP8266 firmware.
 * HW    : STM32 USART3 PB10(TX) PB11(RX) <-> ESP8266
 * UART  : 115200, 8N1
 ************************************************************
**/

#include "esp8266.h"
#include "at_driver.h"
#include "usart.h"
#include "delay.h"
#include "stm32f10x.h"

uint8_t esp8266_init(uint8_t is_first)
{
    uint8_t index = 0;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_AT, "") != 0)
        goto error;

    index++;
    if (is_first == 1) {
        if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_RESTORE, "") != 0)
            goto error;
    } else {
        if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_RST, "") != 0)
            goto error;
    }

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_AT, "") != 0)
        goto error;

    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_ATE, "0") != 0)
        goto error;

    return 0;

error:
    return index;
}

uint8_t esp8266_wifi_connect(char *ssid, char *pwd)
{
    uint8_t index = 0;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_WIFI_SET_MODE, "1") != 0)
        goto error;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_WIFI_CONNECT,
                                     "\"%s\",\"%s\"", ssid, pwd) != 0)
        goto error;
    return 0;
error:
    return index;
}

uint8_t esp8266_mqtt_connect(char *client_id, char *username, char *password,
                             char *host, uint16_t port)
{
    uint8_t index = 0;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_SET_INFO,
                                     "0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"",
                                     client_id, username, password) != 0)
        goto error;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_CONNECT,
                                     "0,\"%s\",%d,1", host, port) != 0)
        goto error;
    return 0;
error:
    return index;
}

uint8_t esp8266_mqtt_subscribe(char *topic, uint8_t qos)
{
    uint8_t index = 0;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_SUBSCRIBE,
                                     "0,\"%s\",%d", topic, qos) != 0)
        goto error;
    return 0;
error:
    return index;
}

uint8_t esp8266_mqtt_publish(char *topic, char *data, uint16_t len,
                             uint8_t qos, uint8_t retain)
{
    uint8_t index = 0;
    index++;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_PUBLISH_RAW,
                                     "0,\"%s\",%d,%d,%d", topic, len, qos, retain) != 0)
        goto error;
    if (at_cmd_format_send_and_recv(AT_LUN_ESP8266, NULL, ESP_MQTT_PUBLISH_DATA,
                                     "%s", data) != 0)
        goto error;
    return 0;
error:
    return index;
}

/* USART3 RX ISR -- feeds received bytes into at_driver buffer */
void USART3_IRQHandler(void)
{
    uint8_t byte;
    if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) {
        byte = (uint8_t)USART3->DR;
        at_uart_recv_handler(AT_LUN_ESP8266, &byte, 1);
        USART_ClearFlag(USART3, USART_FLAG_RXNE);
    }
}
