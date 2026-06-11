#ifndef ESP8266_H
#define ESP8266_H

#include <stdint.h>
#include <stdio.h>
#include "at_driver.h"

/* ---- ESP8266 MQTT AT driver ---- */

uint8_t esp8266_init(uint8_t is_first);
uint8_t esp8266_wifi_connect(char *ssid, char *pwd);
uint8_t esp8266_mqtt_connect(char *client_id, char *username, char *password,
                             char *host, uint16_t port);
uint8_t esp8266_mqtt_subscribe(char *topic, uint8_t qos);
uint8_t esp8266_mqtt_publish(char *topic, char *data, uint16_t len,
                             uint8_t qos, uint8_t retain);

#endif
