#include "wave.h"
#include "tlv5618.h"
#include "delay.h"
#include "dac_dma.h"

static	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
static	NVIC_InitTypeDef		NVIC_InitStructure;

#define DDS_FS		300000UL	/* TLV 路径固定采样率 300kHz ，1s采样300K次*/
#define DDS_SHIFT	24			/* 256 点表 -> 取相位高 8 位 */

static volatile uint32_t s_phase     = 0;
static volatile uint32_t s_phase_inc = 0;

/* DDS：只改频率字，不动相位 */
void dds_set_freq(uint32_t f_out)
{
	if(f_out == 0)
	{
		s_phase_inc = 0;
		return;
	}
	s_phase_inc = (uint32_t)(((uint64_t)f_out << 32) / DDS_FS);
	// f_out 频率，1s有几个波形
	// << 32 表示，一个波形有多少格
	// fs表示，采样频率，1s采样300kHZ
	// f_out << 32 位表示 每一秒走多少格，
	// 例如一个周期一个波形，那么f_out << 32 就是表示一秒要走 2^32 格
	// 一个周期两个波形，一秒就要走 2 * 2^32格，还要除以采样率fs
	// 就得到了每一次采样走多少格。
}

/* DDS：中断里调用，推进相位并返回表索引 0~255 */
uint16_t dds_next_index(void)
{
	s_phase += s_phase_inc;
	return (uint16_t)(s_phase >> DDS_SHIFT);
}

/* 按当前模式计算 ARR（TIM6 周期 = ARR + 1） */
static uint32_t calc_arr(uint32_t freq, uint16_t n_points)
{
	uint32_t arr;

	// 重装载计数器等于 84000000 / 300000 = 280，CNT计数器数到280后触发一次Update
	// PSC设置为0，也就是说 1/84MHz CNT就计数一次，那么就得到周期为 280 / 84MHz = 3.33uS
	// 
	if(output_get_mode() == OUT_TLV_ONLY)
		arr = 84000000UL / DDS_FS;					
	else
		arr = 84000000UL / ((uint32_t)freq * n_points);	

	if(arr < 3)
		arr = 3;
	if(arr > 65536)
		arr = 65536;

	return arr - 1;									/* ARR = period - 1 */
}

void wave_start(uint32_t freq, uint16_t n_points)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
	TLV5618_CS_H();

	TIM_TimeBaseInitStructure.TIM_Prescaler = 0;
	TIM_TimeBaseInitStructure.TIM_Period = (uint16_t)calc_arr(freq, n_points);	/* <<< 关键修复 */
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM6, &TIM_TimeBaseInitStructure);

	TIM_SelectOutputTrigger(TIM6, TIM_TRGOSource_Update);

	if(output_get_mode() == OUT_TLV_ONLY)
		TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);
	else
		TIM_ITConfig(TIM6, TIM_IT_Update, DISABLE);

	NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	s_phase = 0;
	dds_set_freq(freq);

	TIM_Cmd(TIM6, ENABLE);
}

void wave_set_freq(uint32_t freq, uint16_t n_points)
{
	if(freq == 0 || n_points == 0)
		return;

	if(output_get_mode() == OUT_TLV_ONLY)
	{
		dds_set_freq(freq);					/* DDS：只改频率字，ARR 不动 */
	}
	else
	{
		TIM6->ARR = (uint16_t)calc_arr(freq, n_points);
	}
}