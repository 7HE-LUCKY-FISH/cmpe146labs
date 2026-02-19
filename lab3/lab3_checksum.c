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
    static uint8_t data_stream[10240];
    
    srand(12345);
    for (int i = 0; i < 10240; i++){
        data_stream[i] = rand();
    }
    printf("First 4 bytes: 0x%x 0x%x 0x%x 0x%x\n", data_stream[0], data_stream[1],data_stream[2], data_stream[3]);
    printf("Last 4 bytes: 0x%x 0x%x 0x%x 0x%x\n",data_stream[10236], data_stream[10237],data_stream[10238], data_stream[10239]);
    uint32_t checksum = compute_checksum(data_stream, 10240);
    printf("Checksum: 0x%x\n", checksum);
    while (1){
    }
}

