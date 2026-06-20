/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 zoubata <zoubata@yahoo.fr> */
/** \file driver_fmc_gd32.c \brief GD32VF103 FMC: unlock, 1KB page erase, 16-bit program. */
#include "mcu.h"
#include "driver_fmc_gd32.h"
static void unlock(void){ if(FMC_CTL & FMC_CTL_LK){ FMC_KEY=FMC_KEY1; FMC_KEY=FMC_KEY2; } }
void fmc_gd32_init(void){ unlock(); }
bl_status_t fmc_gd32_erase(uint32_t addr, uint32_t len){
    unlock();
    for(uint32_t a=addr & ~(GD32_PAGE_SIZE-1u); a<addr+len; a+=GD32_PAGE_SIZE){
        while(FMC_STAT & FMC_STAT_BUSY){}
        FMC_CTL |= FMC_CTL_PER; FMC_ADDR = a; FMC_CTL |= FMC_CTL_START;
        while(FMC_STAT & FMC_STAT_BUSY){}
        FMC_CTL &= ~FMC_CTL_PER;
    }
    return BL_OK;
}
bl_status_t fmc_gd32_write(uint32_t addr, const uint8_t *data, uint32_t len){
    if((addr & 1u) || (len & 1u)) return BL_ERR_PARAM;
    unlock();
    FMC_CTL |= FMC_CTL_PG;
    for(uint32_t i=0;i<len;i+=2){
        *(volatile uint16_t*)(uintptr_t)(addr+i) = (uint16_t)(data[i] | (data[i+1]<<8));
        while(FMC_STAT & FMC_STAT_BUSY){}
    }
    FMC_CTL &= ~FMC_CTL_PG;
    return BL_OK;
}
bl_status_t fmc_gd32_read(uint32_t addr, uint8_t *data, uint32_t len){
    const uint8_t *s=(const uint8_t*)(uintptr_t)addr;
    for(uint32_t i=0;i<len;i++) data[i]=s[i];
    return BL_OK;
}
