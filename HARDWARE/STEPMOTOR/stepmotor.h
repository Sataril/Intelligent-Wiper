#ifndef __STEPMOTOR_H
#define __STEPMOTOR_H

#include "stm32f10x.h"

#define MOTOR_CLK           RCC_APB2Periph_GPIOA
#define MOTOR_A             GPIO_Pin_1
#define MOTOR_B             GPIO_Pin_2
#define MOTOR_C             GPIO_Pin_3
#define MOTOR_D             GPIO_Pin_4
#define MOTOR_PORT          GPIOA

#define MODE_8BEAT          0
#define MODE_4BEAT_1PHASE   1
#define MODE_4BEAT_2PHASE   2

#define DIR_FORWARD         1
#define DIR_BACKWARD        0
#define RAIN_LOW     1000
#define RAIN_HIGH    2000
#define MOTOR_SPEED_LOW    4000
#define MOTOR_SPEED_MID    2500
#define MOTOR_SPEED_HIGH    1300

void MOTOR_Init(void);
void MOTOR_Move(uint8_t dir, uint8_t mode, uint32_t steps, uint32_t speed_us);
void MOTOR_MoveAngle(uint8_t dir, uint8_t mode, float angle, uint32_t speed_us);
void MOTOR_Stop(void);
uint8_t MOTOR_IsBusy(void);

void MOTOR_Direction(uint8_t dir, uint8_t num, uint8_t dly);
void MOTOR_Direction_Angle(uint8_t dir, uint8_t num, uint16_t angle, uint8_t dly);

#endif
