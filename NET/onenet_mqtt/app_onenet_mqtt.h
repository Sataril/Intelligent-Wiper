#ifndef APP_ONENET_MQTT_H
#define APP_ONENET_MQTT_H

#include <stdint.h>

/* ---- OneNET data point descriptor ---- */
typedef struct {
    char     identifier[32];
    uint8_t  type;       /* 0=bool 1=u32 2=s32 3=f32 4=str */
    union {
        uint8_t  bool_val;
        uint32_t u32_val;
        int32_t  s32_val;
        float    f32_val;
        char     str_val[32];
    } value;
} onenet_pub_data_t;

/* ---- MQTT topic data ---- */
typedef struct {
    char topic[128];
    char json_data[256];
} onenet_mqtt_topic_data_t;

/* ---- MQTT credentials ---- */
typedef struct {
    char host[32];
    uint16_t port;
    char client_id[32];
    char username[32];
    char password[256];
    char publish_topic_post[128];
    char subscribe_topic_post[128];
    char publish_topic_set[128];
    char subscribe_topic_set[128];
} mqtt_info_t;

typedef struct {
    char ssid[32];
    char password[32];
} wifi_info_t;

#define ONENET_DATA_NUM  4

extern onenet_pub_data_t onenet_data[ONENET_DATA_NUM];
extern mqtt_info_t mqtt_info;
extern wifi_info_t wifi_info;

uint8_t onenet_mqtt_publish_post_data(onenet_pub_data_t *data, uint8_t data_num);
uint8_t onenet_mqtt_get_topic_data(char *topic, char *str, onenet_mqtt_topic_data_t *out);
void    onenet_mqtt_parse_property_set(char *json_data, char *msg_id_out);
uint8_t onenet_mqtt_response_property_set(char *msg_id, uint8_t code, char *msg);
void    onenet_data_update(void);

#endif
