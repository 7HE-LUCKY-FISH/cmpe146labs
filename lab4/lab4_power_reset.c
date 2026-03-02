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


_Alignas(DL_FLASHCTL_SECTOR_SIZE) const uint8_t counter[] = {0xff};


void green_led(void){
    DL_GPIO_togglePins(GPIOB, DL_GPIO_PIN_27);
    delay_cycles(32000000);
}

void red_led(void){
    DL_GPIO_setPins(GPIOB, DL_GPIO_PIN_26);
    while (1){}
}


void main(void){
    SYSCFG_DL_init();
    DL_GPIO_enablePower(GPIOB);
    DL_GPIO_initDigitalOutput(IOMUX_PINCM57); //red 
    DL_GPIO_initDigitalOutput(IOMUX_PINCM58); //green
    DL_GPIO_enableOutput(GPIOB, DL_GPIO_PIN_26); //red
    DL_GPIO_enableOutput(GPIOB, DL_GPIO_PIN_27); //green

    uint8_t* flash_address = (uint8_t*)counter;
    uintptr_t addr = ((uintptr_t)flash_address);
    uint8_t* alias = (uint8_t*)(0x00400000 + addr);
    DL_FlashCTL_unprotectSector(FLASHCTL, (uintptr_t)flash_address,DL_FLASHCTL_REGION_SELECT_MAIN);
    uint8_t power_counter[8];
    for(int i=0; i < 8; i++){
        power_counter[i] = alias[i];
    }

    if(power_counter[0] > 0xFA){
        power_counter[0]--;
    }
    if(power_counter[0] <= 0xFA){
        red_led();
    }


    DL_FlashCTL_programMemoryFromRAM8(FLASHCTL, addr, power_counter);

    while(1){
        green_led();
    }
}