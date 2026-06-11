/**
 ************************************************************
 * File  : app_onenet_mqtt.c
 * Desc  : OneNET MQTT data upload/parse layer (SPL adapted)
 *         No cJSON — manual snprintf/sscanf parsing.
 ************************************************************
**/

#include "app_onenet_mqtt.h"
#include "esp8266.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

/* ---- OneNET data definitions ---- */
onenet_pub_data_t onenet_data[ONENET_DATA_NUM] = {
    [0] = { .identifier = "rain",        .value.u32_val = 0, .type = 1 },
    [1] = { .identifier = "motor_speed", .value.u32_val = 0, .type = 1 },
};

/* ---- WiFi / MQTT credentials (modify before use) ---- */
wifi_info_t wifi_info = {
    .ssid     = "ZnS",
    .password = "2023210032",
};

mqtt_info_t mqtt_info = {
    .host       = "mqtts.heclouds.com",
    .port       = 1883,
    .client_id  = "dev-001",
    .username   = "Amd4lzW5w8",
    .password   = "version=2018-10-31&res=products%2FAmd4lzW5w8%2Fdevices%2Fdev-001&et=1812655567&method=md5&sign=pFj%2F6MjkdDWrpSk3jASzgQ%3D%3D",
    .publish_topic_post    = "$sys/Amd4lzW5w8/dev-001/thing/property/post",
    .subscribe_topic_post  = "$sys/Amd4lzW5w8/dev-001/thing/property/post/reply",
    .publish_topic_set     = "$sys/Amd4lzW5w8/dev-001/thing/property/set_reply",
    .subscribe_topic_set   = "$sys/Amd4lzW5w8/dev-001/thing/property/set",
};

static char json_buf[256];

/* Build JSON and publish to OneNET */
uint8_t onenet_mqtt_publish_post_data(onenet_pub_data_t *data, uint8_t data_num)
{
    memset(json_buf, 0, sizeof(json_buf));

    int len = snprintf(json_buf, sizeof(json_buf), "{\"id\":\"123\",\"params\":{");
    if (len >= (int)sizeof(json_buf)) return 0xFF;

    for (uint8_t i = 0; i < data_num; i++) {
        if (i > 0) {
            len += snprintf(json_buf + len, sizeof(json_buf) - len, ",");
            if (len >= (int)sizeof(json_buf)) return 0xFF;
        }
        len += snprintf(json_buf + len, sizeof(json_buf) - len,
                        "\"%s\":{\"value\":", data[i].identifier);
        if (len >= (int)sizeof(json_buf)) return 0xFF;

        switch (data[i].type) {
        case 0: /* bool */
            len += snprintf(json_buf + len, sizeof(json_buf) - len,
                            "%s", data[i].value.bool_val ? "true" : "false");
            break;
        case 1: /* u32 */
        case 2: /* s32 */
            len += snprintf(json_buf + len, sizeof(json_buf) - len,
                            "%d", data[i].value.u32_val);
            break;
        case 3: /* f32 */
            len += snprintf(json_buf + len, sizeof(json_buf) - len,
                            "%.1f", data[i].value.f32_val);
            break;
        case 4: /* str */
            len += snprintf(json_buf + len, sizeof(json_buf) - len,
                            "\"%s\"", data[i].value.str_val);
            break;
        default: return 0xFE;
        }
        if (len >= (int)sizeof(json_buf)) return 0xFF;

        len += snprintf(json_buf + len, sizeof(json_buf) - len, "}");
        if (len >= (int)sizeof(json_buf)) return 0xFF;
    }

    len += snprintf(json_buf + len, sizeof(json_buf) - len, "}}");
    if (len >= (int)sizeof(json_buf)) return 0xFF;

    return esp8266_mqtt_publish((char *)mqtt_info.publish_topic_post,
                                json_buf, len + 2, 0, 0);
}

/* Parse one topic+data line from AT receive buffer */
static uint8_t onenet_parse_topic_line(char *data, onenet_mqtt_topic_data_t *out)
{
    char *t_start, *t_end, *j_start, *j_end;
    memset(out, 0, sizeof(onenet_mqtt_topic_data_t));

    t_start = strchr(data, '$');
    if (!t_start) return 1;
    t_end = strchr(t_start, ',');
    if (!t_end) return 2;

    size_t tlen = t_end - t_start;
    if (tlen >= sizeof(out->topic)) tlen = sizeof(out->topic) - 1;
    strncpy(out->topic, t_start, tlen);
    out->topic[tlen] = '\0';

    j_start = strchr(t_end, '{');
    if (!j_start) return 3;
    j_end = strrchr(j_start, '}');
    if (!j_end) return 4;

    size_t jlen = j_end - j_start + 1;
    if (jlen >= sizeof(out->json_data)) jlen = sizeof(out->json_data) - 1;
    strncpy(out->json_data, j_start, jlen);
    out->json_data[jlen] = '\0';

    return 0;
}

/* Scan receive buffer for a specific topic, parse it */
uint8_t onenet_mqtt_get_topic_data(char *topic, char *str, onenet_mqtt_topic_data_t *out)
{
    char *line_start = str, *line_end;
    uint8_t res = 0;

    while (line_start && *line_start) {
        res = 2;
        line_end = strchr(line_start, '\n');
        if (line_end) *line_end = '\0';

        if (strstr(line_start, topic)) {
            if (line_end) *line_end = '\n';
            res = onenet_parse_topic_line(line_start, out);
            break;
        }
        if (line_end) *line_end = '\n';
        line_start = line_end ? (line_end + 1) : NULL;
    }
    return res;
}

/* Update data values before upload — called from main loop */
void onenet_data_update(void)
{
    /* Values are set directly by main loop:
       onenet_data[0].value.u32_val = rain_value;
       onenet_data[1].value.u32_val = motor_speed; */
}
