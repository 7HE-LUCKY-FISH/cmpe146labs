/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdio.h>
#include "ti_msp_dl_config.h"
#define QUEUE_SIZE 10
struct record {
    uint32_t timestamp;
    uint8_t state;
};
struct record queue[QUEUE_SIZE];
volatile int read_idx;
volatile int write_idx;

void GROUP1_IRQHandler(void){
    static uint32_t prev_state = 0;
    uint32_t interrupt_status =DL_GPIO_getEnabledInterruptStatus(GPIOB,DL_GPIO_PIN_21);
    if ((interrupt_status & DL_GPIO_PIN_21) == DL_GPIO_PIN_21){
        uint32_t s2_state = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_21) & DL_GPIO_PIN_21;

        int next_idx = (write_idx + 1) % QUEUE_SIZE;
        if (next_idx == read_idx){
            printf("Queue full\n");
            return;
        }
        if (s2_state != prev_state){
            if (s2_state){DL_GPIO_togglePins(GPIOB, DL_GPIO_PIN_22);}
            
            uint32_t timestamp = DL_Timer_getTimerCount(TIMG12);
            queue[write_idx].timestamp = timestamp;

            if(s2_state){
                queue[write_idx].state = 1;
            }else{
                queue[write_idx].state = 0;
            }
            write_idx = next_idx;
            
        }
        prev_state = s2_state;
        DL_GPIO_clearInterruptStatus(GPIOB, DL_GPIO_PIN_21);
    }
}

int main(void){
SYSCFG_DL_init();
    DL_GPIO_enablePower(GPIOB);
    DL_GPIO_initDigitalOutput(IOMUX_PINCM50);
    DL_GPIO_initDigitalInput(IOMUX_PINCM50);
    DL_GPIO_enableOutput(GPIOB, DL_GPIO_PIN_22);
    DL_GPIO_clearPins(GPIOB, DL_GPIO_PIN_22);
    DL_GPIO_initDigitalInput(IOMUX_PINCM49);
    DL_GPIO_initPeripheralInputFunctionFeatures(IOMUX_PINCM49,IOMUX_PINCM49_PF_GPIOB_DIO21, DL_GPIO_INVERSION_DISABLE,
    DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_HYSTERESIS_DISABLE,DL_GPIO_WAKEUP_DISABLE);
   
    volatile uint8_t *blue_led_ptr = (volatile uint8_t*)(0x400A2000 + 0x1214 + 0x2);
    volatile uint8_t *s2 = (volatile uint8_t*)(0x400A2000 + 0x1314 + 0x1);
    int led_status = *blue_led_ptr;
   
    DL_GPIO_setUpperPinsPolarity(GPIOB, DL_GPIO_PIN_21_EDGE_RISE_FALL);
    DL_GPIO_clearInterruptStatus(GPIOB, DL_GPIO_PIN_21);


    DL_GPIO_enableInterrupt(GPIOB, DL_GPIO_PIN_21);
    NVIC_EnableIRQ(GPIOB_INT_IRQn);


    DL_Timer_enablePower(TIMG12);
    DL_Timer_ClockConfig config;
    config.clockSel = DL_TIMER_CLOCK_BUSCLK;
    config.divideRatio = DL_TIMER_CLOCK_DIVIDE_1;
    config.prescale = 0;
    DL_Timer_setClockConfig(TIMG12, &config);
    DL_Timer_TimerConfig timerConfig;
    timerConfig.timerMode = DL_TIMER_TIMER_MODE_PERIODIC_UP;
    timerConfig.period = -1;
    timerConfig.startTimer = DL_TIMER_START;
    timerConfig.genIntermInt = DL_TIMER_INTERM_INT_DISABLED;
    timerConfig.counterVal = 0;
    DL_Timer_initTimerMode(TIMG12, &timerConfig);


    uint32_t t0 = 0;
    uint32_t prev_state =0;
    while (1){
        delay_cycles(32000000 / 100);// Delay 10 ms at 32 MHz
        uint32_t cnt =0;
        
        if(read_idx != write_idx){
            uint32_t timestamp = queue[read_idx].timestamp;
            uint32_t state = queue[read_idx].state;
            
            if(state ==1 && prev_state == 0){
                cnt = timestamp - t0;
                float time = (cnt/32000000.0f) * 1000.0f;
                printf("Button release: Read idx: %d, Time: %fms\n", read_idx, time);
                
            }
            prev_state = state;
            t0 = timestamp;
            read_idx = (read_idx + 1) % QUEUE_SIZE;
        }
    }
}
