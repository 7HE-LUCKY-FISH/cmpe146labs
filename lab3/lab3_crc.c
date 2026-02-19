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
#include <stdio.h>
#include <stdlib.h>

#define CRC32_SEED 0xFFFFFFFF


static uint32_t calculateCRC32(uint8_t* data, uint32_t length){
    const uint32_t crc32_poly = 0xEDB88320;
    uint32_t ii, jj, byte, crc, mask;
    crc = CRC32_SEED;
    for(ii=0;ii<length;ii++){
        byte = data[ii];
        crc = crc ^ byte;
        for (jj = 0; jj < 8; jj++){ 
            mask = -(crc & 1);
            crc = (crc >> 1) ^ (crc32_poly & mask);
        }
        }
    return crc;
}
uint32_t compute_checksum(uint8_t* data, uint32_t length){
    uint32_t in_byte[4] = {0,0,0,0};
    for (uint32_t i = 0; i < length; i++){
        uint32_t byte_position = i % 4;
        uint32_t sum = data[i] + in_byte[byte_position];
        if (sum > 0xFF){
            uint32_t carry = sum >> 8;
            sum &= 0xFF;
            in_byte[byte_position] = sum;
            in_byte[(byte_position + 1) % 4] += carry;
        }else{
            in_byte[byte_position] = sum;
        }
    }
    uint32_t checksum = (in_byte[0] << 0) | (in_byte[1] << 8) | (in_byte[2] << 16) | (in_byte[3] << 24);
    return ~checksum;
}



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


    static uint8_t input_data[10240];

    srand(12345);
    for (int i = 0; i < 10240; i++){
        input_data[i] = rand();
    }
    printf("First 4 bytes: 0x%x 0x%x 0x%x 0x%x\n", input_data[0], input_data[1],input_data[2], input_data[3]);
    printf("Last 4 bytes: 0x%x 0x%x 0x%x 0x%x\n", input_data[10236], input_data[10237],input_data[10238], input_data[10239]);

    uint32_t c0 = DL_Timer_getTimerCount(TIMG12);
    uint32_t checksum = compute_checksum(input_data, 10240);
    uint32_t c1 = DL_Timer_getTimerCount(TIMG12);
    uint32_t c_counter = c1 - c0;
    float c_time = (c_counter/32000000.0f) * 1000000.0f;

    printf("Checksum from compute_checksum(): 0x%x\n", checksum);
    printf("Time: %fμs\n", c_time);

    // CRC setup
    DL_CRC_reset(CRC);
    DL_CRC_enablePower(CRC);
    delay_cycles(POWER_STARTUP_DELAY);
    DL_CRC_init(CRC, DL_CRC_32_POLYNOMIAL, DL_CRC_BIT_REVERSED,
    DL_CRC_INPUT_ENDIANESS_LITTLE_ENDIAN, DL_CRC_OUTPUT_BYTESWAP_DISABLED);
    DL_CRC_setSeed32(CRC, CRC32_SEED);

    uint32_t a0 = DL_Timer_getTimerCount(TIMG12);
    for (int i = 0; i < 10240; i++){
        DL_CRC_feedData8(CRC, input_data[i]);
    }
    uint32_t a_crc= DL_CRC_getResult32(CRC);
    uint32_t a1 = DL_Timer_getTimerCount(TIMG12);
    uint32_t a_counter = a1 - a0;
    float a_time = (a_counter/32000000.0f) * 1000000.0f;
    printf("Accelerator checksum: 0x%x\n Time: %fμs\n", a_crc, a_time);
    
    
    
    
    //software
    uint32_t s0 = DL_Timer_getTimerCount(TIMG12);
    uint32_t s_crc = calculateCRC32(input_data, 10240);
    uint32_t s1 = DL_Timer_getTimerCount(TIMG12);
    uint32_t s_counter = s1 - s0;
    float s_time = (s_counter/32000000.0f) * 1000000.0f;
    printf("Software checksum: 0x%x\n Time: %fμs\n", s_crc, s_time);
    
    
    //speedup
    float speedup = s_time/a_time;
    printf("Software vs Accelerator Speedup: %f\n", speedup);
    while (1){
    }
    
}
