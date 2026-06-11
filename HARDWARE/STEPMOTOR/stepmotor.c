#include "stepmotor.h"

typedef struct {
    uint8_t  mode;
    uint8_t  dir;
    uint32_t total_steps;
    uint32_t step_count;
    uint8_t  phase_index;
    uint8_t  phase_max;
    uint8_t  busy;
} MotorCtrl_t;

static MotorCtrl_t motor;

static const uint16_t phase_table[3][8] = {
    { 0x01, 0x03, 0x02, 0x06, 0x04, 0x0C, 0x08, 0x09 },
    { 0x01, 0x02, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 },
    { 0x09, 0x03, 0x06, 0x0C, 0x00, 0x00, 0x00, 0x00 }
};

static void MOTOR_SetPhase(uint16_t phase) {
    GPIO_WriteBit(MOTOR_PORT, MOTOR_A, (phase & 0x01) ? Bit_RESET : Bit_SET);
    GPIO_WriteBit(MOTOR_PORT, MOTOR_B, (phase & 0x02) ? Bit_RESET : Bit_SET);
    GPIO_WriteBit(MOTOR_PORT, MOTOR_C, (phase & 0x04) ? Bit_RESET : Bit_SET);
    GPIO_WriteBit(MOTOR_PORT, MOTOR_D, (phase & 0x08) ? Bit_RESET : Bit_SET);
}

static void MOTOR_TimerInit(void) {
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    TIM_ClearFlag(TIM2, TIM_FLAG_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void MOTOR_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(MOTOR_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin = MOTOR_A | MOTOR_B | MOTOR_C | MOTOR_D;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(MOTOR_PORT, &GPIO_InitStructure);

    MOTOR_Stop();
    MOTOR_TimerInit();
}

void MOTOR_Move(uint8_t dir, uint8_t mode, uint32_t steps, uint32_t speed_us) {
    if (mode > 2 || steps == 0) return;

    motor.mode = mode;
    motor.dir = dir;
    motor.total_steps = steps;
    motor.step_count = 0;
    motor.phase_max = (mode == MODE_8BEAT) ? 7 : 3;

    if (dir == DIR_FORWARD) {
        motor.phase_index = 0;
    } else {
        motor.phase_index = motor.phase_max;
    }

    uint32_t period = (speed_us < 10) ? 9 : (speed_us - 1);
    if (period > 65535) period = 65535;

    TIM_Cmd(TIM2, DISABLE);
    TIM2->ARR = (uint16_t)period;
    TIM_SetCounter(TIM2, 0);
    TIM_ClearFlag(TIM2, TIM_FLAG_Update);
    TIM_Cmd(TIM2, ENABLE);

    motor.busy = 1;
    MOTOR_SetPhase(phase_table[mode][motor.phase_index]);
}

void MOTOR_Stop(void) {
    TIM_Cmd(TIM2, DISABLE);
    GPIO_SetBits(MOTOR_PORT, MOTOR_A | MOTOR_B | MOTOR_C | MOTOR_D);
    motor.busy = 0;
}

uint8_t MOTOR_IsBusy(void) {
    return motor.busy;
}

void MOTOR_MoveAngle(uint8_t dir, uint8_t mode, float angle, uint32_t speed_us) {
    uint32_t steps_per_rev;
    if (mode == MODE_8BEAT) {
        steps_per_rev = 4096;
    } else {
        steps_per_rev = 2048;
    }

    float step_angle = 360.0f / steps_per_rev;
    uint32_t steps = (uint32_t)(angle / step_angle + 0.5f);
    if (steps == 0 && angle > 0) steps = 1;

    MOTOR_Move(dir, mode, steps, speed_us);
}

void MOTOR_Direction(uint8_t dir, uint8_t num, uint8_t dly) {
    uint32_t speed_us = (uint32_t)dly * 1000;
    uint32_t steps = (num == 0) ? 8 : 4;
    MOTOR_Move(dir, num, steps, speed_us);
    while (MOTOR_IsBusy());
}

void MOTOR_Direction_Angle(uint8_t dir, uint8_t num, uint16_t angle, uint8_t dly) {
    uint32_t speed_us = (uint32_t)dly * 1000;
    MOTOR_MoveAngle(dir, num, (float)angle, speed_us);
    while (MOTOR_IsBusy());
}

void TIM2_IRQHandler(void) {
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);

        if (!motor.busy) {
            TIM_Cmd(TIM2, DISABLE);
            return;
        }

        motor.step_count++;
        if (motor.step_count >= motor.total_steps) {
            MOTOR_Stop();
            return;
        }

        if (motor.dir == DIR_FORWARD) {
            motor.phase_index = (motor.phase_index < motor.phase_max) ? 
                                (motor.phase_index + 1) : 0;
        } else {
            motor.phase_index = (motor.phase_index > 0) ? 
                                (motor.phase_index - 1) : motor.phase_max;
        }

        MOTOR_SetPhase(phase_table[motor.mode][motor.phase_index]);
    }
}