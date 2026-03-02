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
#include <stdlib.h>

#define CRC32_SEED 0xFFFFFFFF
#define DMA_CH0_CHAN_ID (0)

static const DL_DMA_Config gDMA_CH0Config = {
    .transferMode = DL_DMA_SINGLE_BLOCK_TRANSFER_MODE,
    .extendedMode = DL_DMA_NORMAL_MODE,
    .destIncrement = DL_DMA_ADDR_UNCHANGED,
    .srcIncrement = DL_DMA_ADDR_INCREMENT,
    .destWidth = DL_DMA_WIDTH_BYTE,
    .srcWidth = DL_DMA_WIDTH_BYTE,
    .trigger = DMA_SOFTWARE_TRIG,
    .triggerType = DL_DMA_TRIGGER_TYPE_EXTERNAL,
};

int size_array[] = {2, 4, 16, 32, 64, 128, 256, 786, 1024, 2048, 4096, 8192, 10240};

volatile bool dma_done = false;

void DMA_IRQHandler(void){
    switch(DL_DMA_getPendingInterrupt(DMA)){
        case DL_DMA_EVENT_IIDX_DMACH0:
            dma_done = true;
            break;
        default:
            break;
    }
}


uint32_t compute_checksum(uint8_t* data, uint32_t length){ 
    uint32_t in_byte[4] = {0,0,0,0}; 
    for (uint32_t i = 0; i < length; i++){
        uint32_t byte_position = i % 4; uint32_t sum = data[i] + in_byte[byte_position]; 
        if (sum > 0xFF){ 
            uint32_t carry = sum >> 8; sum &= 0xFF; in_byte[byte_position] = sum; 
            in_byte[(byte_position + 1) % 4] += carry; }else{ in_byte[byte_position] = sum; 
        } 
    } 
    uint32_t checksum = (in_byte[0] << 0) | (in_byte[1] << 8) | (in_byte[2] << 16) | (in_byte[3] << 24); 
    return ~checksum; 
}



static uint32_t calculateCRC32(uint8_t* data, uint32_t length){ 
    const uint32_t crc32_poly = 0xEDB88320; uint32_t ii, jj, byte, crc, mask; crc = CRC32_SEED; 
    for(ii=0;ii<length;ii++){ 
        byte = data[ii]; crc = crc ^ byte; 
        for (jj = 0; jj < 8; jj++){ 
            mask = -(crc & 1); crc = (crc >> 1) ^ (crc32_poly & mask); 
        } 
    } 
    return crc; 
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

    static uint8_t myData[10240];
    srand(12345);
    
    for (int i = 0; i < 10240; i++){
        myData[i] = rand();
    }

    uint32_t c0 = DL_Timer_getTimerCount(TIMG12);
    uint32_t checksum = compute_checksum(myData, 10240);
    uint32_t c1 = DL_Timer_getTimerCount(TIMG12);
    uint32_t c_counter = c1 - c0;
    float c_time = (c_counter/32000000.0f) * 1000000.0f;


    //accelerator
    // CRC setup
    DL_CRC_reset(CRC);
    DL_CRC_enablePower(CRC);
    delay_cycles(POWER_STARTUP_DELAY);
    DL_CRC_init(CRC, DL_CRC_32_POLYNOMIAL, DL_CRC_BIT_REVERSED,
    DL_CRC_INPUT_ENDIANESS_LITTLE_ENDIAN, DL_CRC_OUTPUT_BYTESWAP_DISABLED);

    DL_CRC_setSeed32(CRC, CRC32_SEED);
    uint32_t accel_time_start = DL_Timer_getTimerCount(TIMG12);
    for (int i = 0; i < 10240; i++){
        DL_CRC_feedData8(CRC, myData[i]);
    }
    uint32_t accel_crc= DL_CRC_getResult32(CRC);
    uint32_t accel_time_end = DL_Timer_getTimerCount(TIMG12);
    uint32_t a_counter = accel_time_end - accel_time_start;
    float accel_time = (a_counter/32000000.0f) * 1000000.0f;
    printf("Accelerator checksum: 0x%x Time: %fμs\n", accel_crc,accel_time);

    //DMA
    DL_DMA_clearInterruptStatus(DMA, DL_DMA_INTERRUPT_CHANNEL0);
    DL_DMA_enableInterrupt(DMA, DL_DMA_INTERRUPT_CHANNEL0);
    DL_DMA_initChannel(DMA, DMA_CH0_CHAN_ID , (DL_DMA_Config *)
    &gDMA_CH0Config);
    NVIC_EnableIRQ(DMA_INT_IRQn);

    int length = sizeof(size_array)/sizeof(size_array[0]);

    for(int i=0; i < length; ++i){
        uint32_t blocksize = size_array[i];
        printf("Block Size: %u \n", blocksize);

        DL_CRC_init(CRC, DL_CRC_32_POLYNOMIAL, DL_CRC_BIT_REVERSED, DL_CRC_INPUT_ENDIANESS_LITTLE_ENDIAN
        , DL_CRC_OUTPUT_BYTESWAP_DISABLED);
        DL_CRC_setSeed32(CRC, CRC32_SEED);
        
        uint32_t accel_start = DL_Timer_getTimerCount(TIMG12);

        for(int j =0; j < blocksize; ++j){
            DL_CRC_feedData8(CRC, myData[j]);
        }

        uint32_t crc_res = DL_CRC_getResult32(CRC);
        uint32_t accel_stop = DL_Timer_getTimerCount(TIMG12);
        
        uint32_t accel_block_time = accel_stop - accel_start;

        float total_time = (accel_block_time/32000000.0f) * 1000000.0f;
        printf("Accelerator checksum: 0x%x\n Accelerator Time: %fμs\n", crc_res, total_time);

        DL_CRC_init(CRC, DL_CRC_32_POLYNOMIAL, DL_CRC_BIT_REVERSED,
        DL_CRC_INPUT_ENDIANESS_LITTLE_ENDIAN,
        DL_CRC_OUTPUT_BYTESWAP_DISABLED);
        DL_CRC_setSeed32(CRC, CRC32_SEED);
        DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&myData[0]);
        DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, DL_CRC_getCRCINAddr(CRC));
        DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, blocksize);
        DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
        DL_CRC_setSeed32(CRC, CRC32_SEED);
        dma_done = false;
        uint32_t dma_time_start = DL_Timer_getTimerCount(TIMG12);
        DL_DMA_startTransfer(DMA, DMA_CH0_CHAN_ID);
        uint32_t dma_time_end = 0;

        
        while (!dma_done){
        }
        
        dma_time_end = DL_Timer_getTimerCount(TIMG12);
        uint32_t d_counterdiff = dma_time_end - dma_time_start;
        float dma_time = (d_counterdiff/32000000.0f) * 1000000.0f;
        uint32_t dma_crc = DL_CRC_getResult32(CRC);
        float speedup_calc = dma_time/accel_time;

        printf("DMA time: %fμs\n", dma_time);
        printf("DMA crc: 0x%x\n", dma_crc);
        printf("Speedup: %f\n", speedup_calc);        
    }

    while (1){
    }
}
