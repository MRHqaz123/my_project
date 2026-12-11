#include "dac_dma.h"
#include "wave.h"
#include "led.h"
#include "key.h"

static 	GPIO_InitTypeDef			GPIO_InitStructure;
static	TIM_TimeBaseInitTypeDef		TIM_TimeBaseInitStructure;
static 	DMA_InitTypeDef				DMA_InitStructure;
static	DAC_InitTypeDef				DAC_InitStructure;

static out_mode_t g_out_mode = OUT_DAC_ONLY;

out_mode_t output_get_mode(void)
{
	return g_out_mode;
}

void output_mode_switch(void)
{
		if(g_out_mode == OUT_DAC_ONLY)
			g_out_mode = OUT_TLV_ONLY;
		else if(g_out_mode == OUT_TLV_ONLY)
			g_out_mode = OUT_DAC_ONLY; 
	
	output_select(g_out_mode);
}


void output_select(out_mode_t mode)
{
	TIM_Cmd(TIM6, DISABLE);
	
	TIM6->ARR = 65535;
	
	DMA_Cmd(DMA1_Stream5, DISABLE);
	TIM_ITConfig(TIM6, TIM_IT_Update, DISABLE);
	wave_idx = 0; 
	
	switch(mode)
	{
		case(OUT_DAC_ONLY):
		{
			DAC_Cmd(DAC_Channel_1, ENABLE);
			DMA_SetCurrDataCounter(DMA1_Stream5, N_POINTS);
			DMA_Cmd(DMA1_Stream5, ENABLE);	
		}break;
		
		case(OUT_TLV_ONLY):
		{
			DAC_Cmd(DAC_Channel_1, DISABLE);
			TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
		}break;
			
	}
	g_out_mode = mode;
	TIM_Cmd(TIM6, ENABLE);
}

void dac_dma_init(void)
{

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	DAC_InitStructure.DAC_Trigger = DAC_Trigger_T6_TRGO;         // TIM6更新事件触发
	DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None; // 不用内部噪声
	DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Enable;  // 输出缓冲使能
	DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_LFSRUnmask_Bit0;
	
	DAC_Init(DAC_Channel_1, &DAC_InitStructure);
	
	DMA_DeInit(DMA1_Stream5);
	
	DMA_InitStructure.DMA_Channel = DMA_Channel_7;
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&(DAC->DHR12R1);
	DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)wave_buf;
	DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;
	DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
	DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
	DMA_InitStructure.DMA_BufferSize = N_POINTS;
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  // 外设地址不变
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;     // 内存地址递增
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
	DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
	
	DMA_Init(DMA1_Stream5, &DMA_InitStructure);
	
	DAC_Cmd(DAC_Channel_1, ENABLE);
	DAC_DMACmd(DAC_Channel_1, ENABLE);
	DMA_Cmd(DMA1_Stream5, ENABLE);

}












