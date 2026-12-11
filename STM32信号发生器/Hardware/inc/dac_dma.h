#ifndef		DAC_DMA_H
#define		DAC_DMA_H

#include "stm32f4xx.h"

typedef enum
{
	OUT_DAC_ONLY = 0,
	OUT_TLV_ONLY = 1,
}out_mode_t;


void dac_dma_init(void);
out_mode_t output_get_mode(void);
void output_select(out_mode_t mode);
void output_mode_switch(void);

#endif
