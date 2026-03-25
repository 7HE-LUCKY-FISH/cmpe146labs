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
#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>


/*
int main(void){
    SYSCFG_DL_init();
    DL_GPIO_enablePower(GPIOB);
    DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26, DL_GPIO_INVERSION_DISABLE,
    DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
    DL_GPIO_WAKEUP_DISABLE);
    int i = 0;
    while (i < 100){
        DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_HYSTERESIS_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_WAKEUP_DISABLE);
        printf("1");
        DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26,DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_RESISTOR_PULL_DOWN,
        DL_GPIO_WAKEUP_DISABLE);
        printf("0");
        i++;
    }
    printf("\n");
    while (1){
        
    }
}
*/



int main(void){
    SYSCFG_DL_init();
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
    DL_GPIO_enablePower(GPIOB);


        //50 samples in the loop
    for (int i=0; i < 50; ++i){
        uint32_t start, stop, start_stop_diff;
        int cycle  =0;
        DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26,
        DL_GPIO_INVERSION_DISABLE, DL_GPIO_HYSTERESIS_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_WAKEUP_DISABLE);
        
        DL_Timer_setTimerCount(TIMG12, 0);
        DL_Timer_startCounter(TIMG12);


        start = DL_Timer_getTimerCount(TIMG12);


        while (cycle < 10){
            DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26,DL_GPIO_INVERSION_DISABLE,
                DL_GPIO_HYSTERESIS_DISABLE, DL_GPIO_RESISTOR_PULL_UP,DL_GPIO_WAKEUP_DISABLE);
            while ((DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_9) & DL_GPIO_PIN_9) ==0){}

            
            DL_GPIO_initDigitalInputFeatures(IOMUX_PINCM26,DL_GPIO_INVERSION_DISABLE, 
                DL_GPIO_HYSTERESIS_DISABLE,DL_GPIO_RESISTOR_PULL_DOWN, DL_GPIO_WAKEUP_DISABLE);
            while ((DL_GPIO_readPins(GPIOB, DL_GPIO_PIN_9) & DL_GPIO_PIN_9) !=0){}

            cycle++;
        }


        stop = DL_Timer_getTimerCount(TIMG12);
        DL_Timer_stopCounter(TIMG12);


        start_stop_diff = stop - start;
        float total_time = start_stop_diff / (3200000.0f);
        
        float freq = (float)10 / total_time;

        printf("Cycle: %2d , %f Hz\n", i+1, freq);
        delay_cycles(3200000);
	
	}
	while (1){
	}
}
