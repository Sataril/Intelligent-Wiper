#include "stm32f10x.h"

#include "usart.h"
#include "delay.h"
#include "oled.h"
#include "rain.h"
#include "adcx.h"
#include "stepmotor.h"

#define NET_ENABLE  1    /* 1=enable ESP8266/OneNET, 0=disable */

#if NET_ENABLE
#include "esp8266.h"
#include "at_driver.h"
#include "app_onenet_mqtt.h"
#endif

u16 value;
u16 motor_speed = MOTOR_SPEED_LOW;
uint8_t wiper_dir = DIR_FORWARD;
#if NET_ENABLE
uint8_t net_ok = 0;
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

        /* Y layout: title at y=0 (h=16), debug at y=20/34/48 (h=12) */

        /* Step 1: ESP8266 AT init */
        OLED_ShowString(0,20,"S1: AT...",10,1);
        ret = esp8266_init(0);
        if (ret != 0) {
            sprintf(tmp,"S1 err=%d", ret);
            OLED_ShowString(0,20,tmp,12,1);
            OLED_ShowString(0,34,"ESP8266 fail",12,1);
            delay_ms(5000);
        } else {
            OLED_ShowString(0,20,"S1 OK   ",10,1);

            /* Step 2: WiFi connect */
            OLED_ShowString(0,34,"S2: WiFi...",12,1);
            ret = esp8266_wifi_connect(wifi_info.ssid, wifi_info.password);
            if (ret != 0) {
                sprintf(tmp,"S2 err=%d", ret);
                OLED_ShowString(0,34,tmp,12,1);
                delay_ms(5000);
            } else {
                OLED_ShowString(0,34,"S2 OK   ",10,1);

                /* Step 3: MQTT connect */
                OLED_ShowString(0,48,"S3: MQTT...",12,1);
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

        /* Show final status on line 6 */
        if (net_ok)
            OLED_ShowString(0,56,"Online",8,1);
        else
            OLED_ShowString(0,56,"Offline",8,1);
    }
    static u16 tick = 0;
#endif

    while (1)
    {

        value = RAIN_GetData();

        DBG_PRINT("rain: %d\r\n", value);

        OLED_ShowNum(80,0,value,4,16,1);

        if (!MOTOR_IsBusy())
        {
            if (value < 800)
                motor_speed = MOTOR_SPEED_LOW;
            else if (value < 2000)
                motor_speed = MOTOR_SPEED_MID;
            else
                motor_speed = MOTOR_SPEED_HIGH;

            MOTOR_MoveAngle(wiper_dir, MODE_8BEAT, 90.0f, motor_speed);
            wiper_dir = (wiper_dir == DIR_FORWARD) ? DIR_BACKWARD : DIR_FORWARD;
        }

#if NET_ENABLE
        /* Check for incoming MQTT data */
        {
            uint8_t idx = at_get_monitor_match_index(AT_LUN_ESP8266);
            if (idx != 0xFF) {
                char *str = at_get_recv_buffer(AT_LUN_ESP8266);
                onenet_mqtt_topic_data_t topic_data;
                /* Process property_set topic if matched */
                if (onenet_mqtt_get_topic_data((char *)mqtt_info.subscribe_topic_set,
                                               str, &topic_data) == 0) {
                    DBG_PRINT("Got topic: %s\r\n", topic_data.topic);
                }
                at_clear_recv_buffer(AT_LUN_ESP8266);
            }
        }

        /* Periodic upload every ~5 seconds */
        if (net_ok) {
            tick++;
            if (tick >= 50) {
                tick = 0;
                onenet_data[0].value.u32_val = value;
                onenet_data[1].value.u32_val = motor_speed;
                onenet_mqtt_publish_post_data(onenet_data, ONENET_DATA_NUM);
            }
        }
#endif

        delay_ms(100);
    }
}
