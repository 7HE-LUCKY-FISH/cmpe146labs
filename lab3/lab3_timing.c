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

int main(void){

    //set pin
    SYSCFG_DL_init();
    DL_GPIO_enablePower(GPIOB);
    DL_GPIO_initDigitalOutput(IOMUX_PINCM50);
    DL_GPIO_initDigitalInput(IOMUX_PINCM50);
    DL_GPIO_enableOutput(GPIOB, DL_GPIO_PIN_22);
    DL_GPIO_clearPins(GPIOB, DL_GPIO_PIN_22);

    DL_GPIO_initDigitalInput(IOMUX_PINCM49);

    DL_GPIO_initPeripheralInputFunctionFeatures(IOMUX_PINCM49,IOMUX_PINCM49_PF_GPIOB_DIO21,DL_GPIO_INVERSION_DISABLE,
    DL_GPIO_RESISTOR_PULL_UP,DL_GPIO_HYSTERESIS_DISABLE,DL_GPIO_WAKEUP_DISABLE);

    volatile uint8_t *blue_led =(volatile uint8_t *)(0x400A2000 + 0x1214 + 0x2);

    volatile uint8_t *s2 =(volatile uint8_t *)(0x400A2000 + 0x1314 + 0x1);

    int led_status = *blue_led;
    uint32_t status_pb = DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_21);
    //random timer set up 
    DL_Timer_enablePower(TIMG12);

    DL_Timer_ClockConfig config;
    config.clockSel = DL_TIMER_CLOCK_BUSCLK;
    config.divideRatio = DL_TIMER_CLOCK_DIVIDE_1;
    config.prescale = 0;
    DL_Timer_setClockConfig(TIMG12, &config);
    // why no work
    DL_Timer_TimerConfig timerConfig;
    timerConfig.timerMode = DL_TIMER_TIMER_MODE_PERIODIC_UP;
    timerConfig.period = (uint32_t)-1;
    timerConfig.startTimer = DL_TIMER_START;
    timerConfig.genIntermInt = DL_TIMER_INTERM_INT_DISABLED;
    timerConfig.counterVal = 0;
    DL_Timer_initTimerMode(TIMG12, &timerConfig);

    uint32_t counter_value = DL_Timer_getTimerCount(TIMG12);

    while (1){
        uint32_t t0 = 0;
        uint32_t t1 = 0;

        while (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_21) != 0){
            t0 = DL_Timer_getTimerCount(TIMG12);
        }

        while (DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_21) == 0){
            t1 = DL_Timer_getTimerCount(TIMG12);
        }

        uint32_t counterdiff = t1 - t0;
        float time = (counterdiff / 32000000.0f) * 1000.0f;

        printf("Time: %f ms\n", time);
    }
}
