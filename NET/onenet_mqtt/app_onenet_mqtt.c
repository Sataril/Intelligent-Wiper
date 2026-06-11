/**
 ************************************************************
 * File  : app_onenet_mqtt.c (SPL adapted, offset fix)
 ************************************************************
**/

#include "app_onenet_mqtt.h"
#include "esp8266.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

onenet_pub_data_t onenet_data[ONENET_DATA_NUM] = {
    [0] = { .identifier = "rain",         .value.u32_val = 0, .type = 1 },
    [1] = { .identifier = "Motor_Status", .value.s32_val = 0, .type = 2 },
    [2] = { .identifier = "SwitchSignal", .value.bool_val = 1, .type = 0 },
    [3] = { .identifier = "CtrlSignal",   .value.s32_val = 0, .type = 2 },
};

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

uint8_t onenet_mqtt_publish_post_data(onenet_pub_data_t *data, uint8_t data_num)
{
    memset(json_buf, 0, sizeof(json_buf));
    int len = snprintf(json_buf, sizeof(json_buf), "{\"id\":\"123\",\"params\":{");
    if (len >= (int)sizeof(json_buf)) return 0xFF;
    for (uint8_t i = 0; i < data_num; i++) {
        if (i > 0) { len += snprintf(json_buf+len, sizeof(json_buf)-len, ","); if (len>=(int)sizeof(json_buf)) return 0xFF; }
        len += snprintf(json_buf+len, sizeof(json_buf)-len, "\"%s\":{\"value\":", data[i].identifier);
        if (len >= (int)sizeof(json_buf)) return 0xFF;
        switch (data[i].type) {
        case 0: len += snprintf(json_buf+len, sizeof(json_buf)-len, "%s", data[i].value.bool_val?"true":"false"); break;
        case 1: case 2: len += snprintf(json_buf+len, sizeof(json_buf)-len, "%d", data[i].value.u32_val); break;
        case 3: len += snprintf(json_buf+len, sizeof(json_buf)-len, "%.1f", data[i].value.f32_val); break;
        case 4: len += snprintf(json_buf+len, sizeof(json_buf)-len, "\"%s\"", data[i].value.str_val); break;
        default: return 0xFE;
        }
        if (len >= (int)sizeof(json_buf)) return 0xFF;
        len += snprintf(json_buf+len, sizeof(json_buf)-len, "}");
        if (len >= (int)sizeof(json_buf)) return 0xFF;
    }
    len += snprintf(json_buf+len, sizeof(json_buf)-len, "}}");
    if (len >= (int)sizeof(json_buf)) return 0xFF;
    return esp8266_mqtt_publish((char *)mqtt_info.publish_topic_post, json_buf, len, 0, 0);
}

static uint8_t onenet_parse_topic_line(char *data, onenet_mqtt_topic_data_t *out)
{
    char *t_start, *t_end, *j_start, *j_end;
    int depth;
    memset(out, 0, sizeof(onenet_mqtt_topic_data_t));
    t_start = strchr(data, '$'); if (!t_start) return 1;
    t_end = strchr(t_start, ','); if (!t_end) return 2;
    size_t tlen = t_end-t_start; if (tlen>=sizeof(out->topic)) tlen=sizeof(out->topic)-1;
    strncpy(out->topic, t_start, tlen); out->topic[tlen]='\0';
    j_start = strchr(t_end, '{'); if (!j_start) return 3;
    /* Bracket counting: find the matching } for the first {, not strrchr */
    depth = 1; j_end = j_start + 1;
    while (*j_end && depth > 0) {
        if (*j_end == '{') depth++;
        if (*j_end == '}') depth--;
        j_end++;
    }
    if (depth != 0) return 4;   /* unmatched braces */
    j_end--;  /* back to the matching } */
    size_t jlen = j_end-j_start+1; if (jlen>=sizeof(out->json_data)) jlen=sizeof(out->json_data)-1;
    strncpy(out->json_data, j_start, jlen); out->json_data[jlen]='\0';
    return 0;
}

uint8_t onenet_mqtt_get_topic_data(char *topic, char *str, onenet_mqtt_topic_data_t *out)
{
    char *ls=str, *le; uint8_t res=0;
    while(ls && *ls){ res=2; le=strchr(ls,'\n'); if(le)*le='\0';
        if(strstr(ls,topic)){ if(le)*le='\n'; res=onenet_parse_topic_line(ls,out); break; }
        if(le)*le='\n'; ls=le?(le+1):NULL; }
    return res;
}

/* Fixed offsets: "SwitchSignal":{"value": = 24 chars, "CtrlSignal":{"value": = 22 chars */
/* OneNET downlink format: {"params":{"SwitchSignal":false,"CtrlSignal":0}}
 * NOT the same as uplink format (which has nested {"value":...}).
 * Parser: find key -> find colon -> skip whitespace -> read value. */
void onenet_mqtt_parse_property_set(char *json_data, char *msg_id_out)
{
    char *ptr; int ival;
    if(msg_id_out) msg_id_out[0]='\0';

    /* Extract msg_id */
    ptr = strstr(json_data, "\"id\"");
    if(ptr && msg_id_out) {
        ptr = strchr(ptr, ':');
        if(ptr) { ptr++; while(*ptr==' '||*ptr=='"') ptr++; sscanf(ptr, "%31[^\"]", msg_id_out); }
    }

    /* Parse CtrlSignal: find "CtrlSignal" -> colon -> value */
    ptr = strstr(json_data, "\"CtrlSignal\"");
    if(ptr) {
        ptr = strchr(ptr, ':');
        if(ptr) {
            ptr++; while(*ptr==' '||*ptr=='"') ptr++;
            if(*ptr=='t'||*ptr=='f') { onenet_data[3].value.s32_val=(*ptr=='t')?1:0; }
            else { sscanf(ptr,"%d",&ival); if(ival>=0&&ival<=3) onenet_data[3].value.s32_val=ival; }
        }
    }

    /* Parse SwitchSignal: find "SwitchSignal" -> colon -> value */
    ptr = strstr(json_data, "\"SwitchSignal\"");
    if(ptr) {
        ptr = strchr(ptr, ':');
        if(ptr) {
            ptr++; while(*ptr==' '||*ptr=='"') ptr++;
            if(*ptr=='t'||*ptr=='T')      onenet_data[2].value.bool_val=1;
            else if(*ptr=='f'||*ptr=='F') onenet_data[2].value.bool_val=0;
            else { sscanf(ptr,"%d",&ival); onenet_data[2].value.bool_val=(ival!=0)?1:0; }
        }
    }
}

uint8_t onenet_mqtt_response_property_set(char *msg_id, uint8_t code, char *msg)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "{\"id\":\"%s\",\"code\":%d,\"msg\":\"%s\"}", msg_id, code, msg);
    return esp8266_mqtt_publish((char *)mqtt_info.publish_topic_set, buf, strlen(buf)+2, 0, 0);
}

void onenet_data_update(void) {}
