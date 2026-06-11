#include "stm32f10x.h"

#include "usart.h"
#include "delay.h"
#include "oled.h"
#include "rain.h"
#include "adcx.h"
#include "stepmotor.h"

#define NET_ENABLE  1

#if NET_ENABLE
#include "esp8266.h"
#include "at_driver.h"
#include "app_onenet_mqtt.h"
#include <string.h>
#endif

u16 value;
u16 motor_speed = MOTOR_SPEED_LOW;
uint8_t wiper_dir = DIR_FORWARD;
#if NET_ENABLE
uint8_t net_ok = 0;
uint8_t switch_signal = 1;
int32_t ctrl_signal = 0;
#endif

int main(void)
{
    SystemInit();
    delay_init(72);
    RAIN_Init();
    MOTOR_Init();
#if DBG_ENABLE
    USART1_Config();
#endif

    OLED_Init();
    delay_ms(1000);
    OLED_Clear();
    OLED_ShowChinese(0,0,0,16,1);    // yu
    OLED_ShowChinese(16,0,1,16,1);   // liang
    OLED_ShowChar(32,0,':',16,1);

#if NET_ENABLE
    USART3_Config();
    USART3_IRQ_Enable();
    at_init();
    {
        uint8_t ret;
        char tmp[16];
        //OLED_ShowString(0,20,"S1: AT...",10,1);
        ret = esp8266_init(0);
        if (ret != 0) {
            sprintf(tmp,"S1 err=%d", ret);
            //OLED_ShowString(0,20,tmp,12,1);
            delay_ms(5000);
        } else {
            //OLED_ShowString(0,20,"S1 OK   ",10,1);
            //OLED_ShowString(0,34,"S2: WiFi...",12,1);
            ret = esp8266_wifi_connect(wifi_info.ssid, wifi_info.password);
            if (ret != 0) {
                sprintf(tmp,"S2 err=%d", ret);
                OLED_ShowString(0,34,tmp,12,1);
                delay_ms(5000);
            } else {
                OLED_ShowString(0,34,"S2 OK   ",10,1);
                //OLED_ShowString(0,48,"S3: MQTT...",12,1);
                ret = esp8266_mqtt_connect(mqtt_info.client_id, mqtt_info.username,
                                         mqtt_info.password, mqtt_info.host, mqtt_info.port);
                if (ret != 0) {
                    sprintf(tmp,"S3 err=%d", ret);
                    OLED_ShowString(0,48,tmp,12,1);
                    delay_ms(5000);
                } else {
                    OLED_ShowString(0,48,"S3 OK  ",10,1);
                    esp8266_mqtt_subscribe(mqtt_info.subscribe_topic_set, 0);
                    esp8266_mqtt_subscribe(mqtt_info.subscribe_topic_post, 0);
                    net_ok = 1;
                    delay_ms(1000);
                }
            }
        }
        if (net_ok)
            OLED_ShowString(0,56,"Online",8,1);
        else
            OLED_ShowString(0,56,"Offline",8,1);
    }
    static u16 tick = 0;
    static u16 mon_hit = 0, mon_miss = 0, tpc_hit = 0, tpc_miss = 0;
#endif

    while (1)
    {
        value = RAIN_GetData();
        DBG_PRINT("rain: %d\r\n", value);
        OLED_ShowNum(80,0,value,4,16,1);

#if NET_ENABLE
        switch_signal = onenet_data[2].value.bool_val;
        ctrl_signal  = onenet_data[3].value.s32_val;
#endif

        OLED_ShowString(80, 16, switch_signal ? "Auto  " : "Manual", 8, 1);

        /* ---- Debug: OLED line 4-5 show onenet_data raw values ---- */
#if NET_ENABLE
        {
            char dbg[16];
            sprintf(dbg, "SS=%d CS=%d", onenet_data[2].value.bool_val,
                    (int)onenet_data[3].value.s32_val);
            OLED_ShowString(0, 30, dbg, 8, 1);
            sprintf(dbg, "M+%d -%d", mon_hit, mon_miss);
            OLED_ShowString(0, 40, dbg, 8, 1);
            sprintf(dbg, "T+%d -%d", tpc_hit, tpc_miss);
            OLED_ShowString(0, 50, dbg, 8, 1);
        }
#endif

        /* ---- Motor control ---- */
        if (!switch_signal) {
            if (ctrl_signal == 0)
                MOTOR_Stop();
            else if (!MOTOR_IsBusy()) {
                if (ctrl_signal == 1)      motor_speed = MOTOR_SPEED_LOW;
                else if (ctrl_signal == 2) motor_speed = MOTOR_SPEED_MID;
                else                       motor_speed = MOTOR_SPEED_HIGH;
                MOTOR_MoveAngle(wiper_dir, MODE_8BEAT, 90.0f, motor_speed);
                wiper_dir = (wiper_dir == DIR_FORWARD) ? DIR_BACKWARD : DIR_FORWARD;
            }
        } else {
            if (value < 100) {
                MOTOR_Stop();
            } else {
                if (!MOTOR_IsBusy()) {
                    if (value < 1000)      motor_speed = MOTOR_SPEED_LOW;
                    else if (value < 2000) motor_speed = MOTOR_SPEED_MID;
                    else                   motor_speed = MOTOR_SPEED_HIGH;
                    MOTOR_MoveAngle(wiper_dir, MODE_8BEAT, 90.0f, motor_speed);
                    wiper_dir = (wiper_dir == DIR_FORWARD) ? DIR_BACKWARD : DIR_FORWARD;
                }
            }
        }

#if NET_ENABLE
        {
            static char mqtt_recv_buf[AT_RECV_BUFFER_SIZE];
            uint8_t idx = at_get_monitor_match_index(AT_LUN_ESP8266);
            uint8_t has_data = (idx != 0xFF);

            if (has_data) {
                mon_hit++;
                __disable_irq();
                memcpy(mqtt_recv_buf, at_get_recv_buffer(AT_LUN_ESP8266),
                       AT_RECV_BUFFER_SIZE);
                at_clear_recv_buffer(AT_LUN_ESP8266);
                __enable_irq();
            } else {
                mon_miss++;
            }

            /* Process saved downlink first (update values before any upload) */
            if (has_data) {
                onenet_mqtt_topic_data_t topic_data;
                if (onenet_mqtt_get_topic_data((char *)mqtt_info.subscribe_topic_set,
                                               mqtt_recv_buf, &topic_data) == 0) {
                    tpc_hit++;
                    char msg_id[32];
                    onenet_mqtt_parse_property_set(topic_data.json_data, msg_id);
                    switch_signal = onenet_data[2].value.bool_val;
                    ctrl_signal  = onenet_data[3].value.s32_val;
                    /* Explicit double-sync: ensure upload buffer carries new state */
                    onenet_data[2].value.bool_val = switch_signal;
                    onenet_data[3].value.s32_val  = ctrl_signal;
                    onenet_mqtt_response_property_set(msg_id, 200, "success");
                    delay_ms(250);  /* avoid AT command collision with next publish */
                    onenet_mqtt_publish_post_data(onenet_data, ONENET_DATA_NUM);
                    tick = 0;
                } else {
                    tpc_miss++;
                    OLED_ShowString(0, 50, mqtt_recv_buf, 8, 0);
                }
            }

            /* Periodic upload (skip this round if downlink just triggered an upload) */
            if (net_ok && !has_data) {
                tick++;
                if (tick >= 50) {
                    tick = 0;
                    onenet_data[0].value.u32_val = value;
                    if (switch_signal) {
                        /* Auto mode: Motor_Status from rain sensor */
                        if (value < 100)       onenet_data[1].value.s32_val = 0;
                        else if (value < 1000) onenet_data[1].value.s32_val = 1;
                        else if (value < 2000) onenet_data[1].value.s32_val = 2;
                        else                   onenet_data[1].value.s32_val = 3;
                    } else {
                        /* Manual mode: Motor_Status = CtrlSignal */
                        onenet_data[1].value.s32_val = ctrl_signal;
                    }
                    onenet_mqtt_publish_post_data(onenet_data, ONENET_DATA_NUM);
                }
            }
        }
#endif

        delay_ms(100);
    }
}
