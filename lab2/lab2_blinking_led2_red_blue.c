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
#include <stdio.h>


int main(void){
   //Blue LED
   SYSCFG_DL_init();
   DL_GPIO_enablePower(GPIOB);
   DL_GPIO_initDigitalOutput(IOMUX_PINCM50);
   DL_GPIO_initDigitalInput(IOMUX_PINCM50);
   DL_GPIO_enableOutput(GPIOB, DL_GPIO_PIN_22);
   DL_GPIO_clearPins(GPIOB, DL_GPIO_PIN_22);

   //Red LED
   DL_GPIO_enablePower(GPIOA);
   DL_GPIO_initDigitalOutput(IOMUX_PINCM1);
   DL_GPIO_initDigitalInput(IOMUX_PINCM1);
   DL_GPIO_enableOutput(GPIOA, DL_GPIO_PIN_0);
   DL_GPIO_clearPins(GPIOA, DL_GPIO_PIN_0);


   // GPIO1 Base 0x400A2000 for Blue
   // GPIO1 Base 0x400A0000 for Red


   // 1280h DOUT31_0


   // 1380h DIN31_0


   // 1214h DOUT23_20   bit 20 we need bit 22 so we add 2


   volatile uint8_t *blue_ptr = (volatile uint8_t*) (0x400A2000 + 0x1214 +0x2);
   volatile uint8_t *red_ptr  = (volatile uint8_t*) (0x400A0000 + 0x1200); // 0x1218 +0x2
    //DL_GPIO_initDigitalOutputFeatures(IOMUX_PINCM1,DL_GPIO_INVERSION_ENABLE,DL_GPIO_RESISTOR_NONE,DL_GPIO_DRIVE_STRENGTH_LOW, DL_GPIO_HIZ_DISABLE);
   while (1){
       printf("alias address blue %p\n", blue_ptr);
       printf("alias address red %p\n", red_ptr);
       *blue_ptr = 1;
       *red_ptr =0;
       delay_cycles(32000000);
       *blue_ptr =0;
       *red_ptr =1;
       delay_cycles(32000000);

   }

}
