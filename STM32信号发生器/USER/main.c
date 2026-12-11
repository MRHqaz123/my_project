#include "stm32f4xx.h"
#include "led.h"
#include "sys.h"
#include "delay.h"
#include "key.h"
#include "beep.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "bmp.h"
#include "oled.h"
#include "ec11.h"
#include "tlv5618.h"
#include "wave.h"
#include "dac_dma.h"


static	GPIO_InitTypeDef 			GPIO_InitStructure;
static	USART_InitTypeDef			USART_InitStructure;

#define PARAM_FREQ	0
#define PARAM_AMPL	1
#define	PARAM_DUTY	2
#define PARAM_WAVE	3
#define	PARAM_COUNT	4

#define WAVE_SIN	0
#define WAVE_SQU	1
#define	WAVE_TRI	2
#define	WAVE_SAW	3
#define WAVE_COUNT	4

// 指针数组,数组内的每一个元素都是一个指针
volatile char *wave_name[WAVE_COUNT] = {"sin", "squ", "tri", "saw"};

// 索引，用于切换当前调整的参数
static uint8_t g_param = PARAM_FREQ;

uint16_t wave_idx = 0;
// 参数数值value

static uint32_t g_freq = 100; // Hz
static int16_t g_ampl = 1500;   // mV   
static int16_t g_duty = 50;  // %
static int8_t g_wave = WAVE_SIN;

/***********扫频*****************/

static uint8_t sw_on = 0;
static uint32_t sw_start = 100;
static uint32_t sw_stop = 5000;
static uint32_t sw_step = 10;
static uint32_t sw_dwell = 50;
static uint32_t sw_cur = 100;
static uint32_t sw_tick = 0;
static int8_t sw_dir = 1;

/*********************************/


/**************************************************************/
/* Minimum retarget functions for ARM DS-5 Professional / Keil MDK */
/**************************************************************/
#pragma import(__use_no_semihosting_swi)


struct __FILE { int handle; /* Add whatever you need here */ };
FILE __stdout;
FILE __stdin;

// 我们需要实现fptc函数，然后可以使用printf
int fputc(int ch, FILE *f) 
{
    while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) != SET) /*empty*/;
    USART_SendData(USART1, ch);
    
    return ch;
}

void _sys_exit(int return_code) {
label: goto label; /* endless loop */
}


void usart1_init(uint32_t baud)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);   
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;    // 上拉
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;  
    GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	
	// 串口配置（波特率，数据为，奇偶校验，流控，模式）
	USART_InitStructure.USART_BaudRate = baud;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART1, &USART_InitStructure);
	
	// 使能
	USART_Cmd(USART1, ENABLE);
}


// 扫频
static void sweep_task(void)
{
	if(!sw_on) 
		return;
	
	if(++sw_tick < sw_dwell)
		return;
	sw_tick = 0;
	
	if(sw_dir > 0)
	{
		sw_cur += sw_step;
		if(sw_cur >= sw_stop)
		{
			sw_cur = sw_stop;
			sw_dir = -1;
		}
	}
	else
	{
		if(sw_cur <= sw_start + sw_step)
		{
			sw_cur = sw_start;
			sw_dir = 1;
		}
		else
		{
			sw_cur -= sw_step;
		}
	}
	
	g_freq = sw_cur;
	wave_set_freq(g_freq, N_POINTS);
	OLED_ShowNum(56, 1, g_freq, 6, 12);
}



// 幅度值UI界面更新，因为涉及负数，需要判断正负
static void UI_ampl_update(void)
{
	uint8_t neg = 0;
	int32_t V = g_ampl;  // g_ampl 是全局变量，取绝对值操作不能使用他本身
	if(V < 0)
	{
		neg = 1;
		V = -g_ampl;
	}
	
	OLED_ShowString(48, 3, (uint8_t *)(neg ? "-" : " "), 2);
	
	OLED_ShowNum(56, 3, V, 6, 12);
}

// 参数UI界面更新
void UI_value_update(void)
{
	UI_ampl_update();
	OLED_ShowNum(56, 1, g_freq, 6, 12);
	OLED_ShowNum(56, 5, g_duty, 6, 12);
}

// mode 更新
static void UI_mode_update(void)
{
	const char *m = (output_get_mode() == OUT_DAC_ONLY ? "DAC" : "TLV");
	OLED_ShowString(104, 7, (uint8_t *)m, 3);
}

// 光标UI界面更新
static void UI_cursor_update(void)
{
	OLED_ShowString(0, 1, (uint8_t *)(g_param == PARAM_FREQ ? ">" : " "), 2);
	OLED_ShowString(0, 3, (uint8_t *)(g_param == PARAM_AMPL ? ">" : " "), 2);
	OLED_ShowString(0, 5, (uint8_t *)(g_param == PARAM_DUTY ? ">" : " "), 2);
	OLED_ShowString(0, 7, (uint8_t *)(g_param == PARAM_WAVE ? ">" : " "), 2);
}

// 波形UI界面更新
static void UI_wave_update(void)
{
	OLED_ShowString(48, 7, (uint8_t *)wave_name[g_wave], 4);
}

// 模式选择：限制频率上限
static uint32_t freq_max(void)
{
	return (output_get_mode() == OUT_DAC_ONLY ? 27000 : 5000);
}

// 模式选择：限制幅度上限
static uint32_t ampl_max(void)
{
	return (output_get_mode() == OUT_TLV_ONLY ? 8100 : 3300);
}

// 模式选择：改变幅度倍率
static double ampl_div(void)
{
	return (output_get_mode() == OUT_TLV_ONLY ? (double)4 : 1.61);
}

// 加减函数
static void param_adjust(int8_t dir)
{
	switch(g_param)
	{
		// 调整频率
		/* 步进调节
		
		10   到 100   区间 步长为10
		100  到 1000  区间 步长为100
		1000 到 10000 区间 步长为1000
		
		递减判断是否等于100、1000、10000，如果是，则减对应 步长/10
		防止出现频率为1000，以步长为 1000 直接减到0
		
		*/
		case(PARAM_FREQ):
		{
			if(g_freq >= 10 && g_freq < 100)   
				g_freq += dir * 10;
			else if(g_freq >= 100 && g_freq < 1000)
			{
				if(g_freq == 100)
				{
					if(dir == -1)
						g_freq += dir * 10;
					else 
						g_freq += dir * 100;
				}
				else
					g_freq += dir * 100;
			}
			else if(g_freq >= 1000 && g_freq < 28000)
			{
				if(output_get_mode() == OUT_TLV_ONLY)
				{
					if(g_freq >= 1000)
						g_freq += dir * 100;
				}
				else if(g_freq == 1000)
				{
					if(dir == -1)
						g_freq += dir * 100;
					else 
						g_freq += dir * 1000;
				}
				else
					g_freq += dir * 1000;
			}
			
	
			if(g_freq < 10)
				g_freq = 10; 
			if(g_freq > freq_max())  // 实测波形频率上限为27.34KHz
				g_freq = freq_max();
		}
		break;
		
		// 调整幅度
		case(PARAM_AMPL):
		{
			g_ampl += dir * 100;
			
			// 当g_ampl == 0后，因为它是一个uint16_t类型，所以再减就会绕到
			// 65536，经过判断满足了g_ampl > ampl_max(),就变成了最大值
			// 解决方法是把 g_ampl 改为int16_t类型
			if(g_ampl <= 0)      
				g_ampl = 0;
			else if(g_ampl > ampl_max())
				g_ampl = ampl_max();
		}
		break;
		
		// 调整占空比 
		case(PARAM_DUTY):
		{
			g_duty += dir * 1;
			if(g_duty <= 1)
				g_duty = 1;
			else if(g_duty > 99)
				g_duty = 99;
		}
		break;
		
		case(PARAM_WAVE):
		{
			if(dir == 1)
			{
				g_wave += 1;
				if(g_wave == 4)
					g_wave = 0;
			}
			else if(dir == -1)
			{
				g_wave -= 1;
				if(g_wave == -1)
					g_wave = 3;
			}
		}
	}
}

int main()
{ 
	int8_t step;
	int32_t total = 0;
	uint16_t tick = 0;
	uint16_t ampl_code = 0;
	uint16_t key = 0;
	
    // 初始化
    usart1_init(115200);
	key_init();
	ec11_init();
	tlv5618_init();
	OLED_Init();			//初始化OLED
	OLED_Clear(); 
	dac_dma_init();
	led_init();
	
	// OLED显示 （x，y，要显示的字符，字符Size+1）
	
	
	OLED_ShowString(8, 1, "freq:", 5);
	OLED_ShowString(112, 1, "Hz", 3);
	
	
	OLED_ShowString(8, 3, "ampl:", 5);
	OLED_ShowString(112, 3, "mV", 2);
	
	OLED_ShowString(8, 5, "duty:", 5);
	OLED_ShowString(120, 5, "%", 2);
	
	
	OLED_ShowString(8, 7, "wave:", 5);

	UI_wave_update();
	UI_value_update();
	UI_cursor_update();
	UI_mode_update();
	
	wave_build_sin(1500 / ampl_div());
	
	// wave_build_square(g_ampl / ampl_div(), 50);
	
	wave_start(100, N_POINTS);
		
	output_select(OUT_DAC_ONLY);
	
	while(1) 
	{	
		key = key_scan();
		// 按键切换模式
		if(key == 0)
		{
			output_mode_switch();
			
			g_freq = 100;
			g_ampl = 1500;
			g_duty = 50;
			g_wave = WAVE_SIN;
			
			wave_build_sin((uint16_t)(g_ampl / ampl_div()));
			
			wave_start(g_freq, N_POINTS);
	
			UI_value_update();
			UI_mode_update();
		}
		
		if(key == 1)
		{
			sw_on = !sw_on;
			if(sw_on)
			{
				sw_cur = sw_start;
				sw_tick = 0;
				sw_dir = 1;
				LED0_ON;
			}
			else 
				LED0_OFF;
		}
		
		
		// 检测旋钮是否按下，按下就更新光标和要更改的参数g_param
		if(ec11_press_event())
		{
			g_param = (g_param + 1) % PARAM_COUNT;
			UI_cursor_update();
		}
		
		// 根据g_param确定更改的是哪一个参数
		switch(g_param)
		{
			case(PARAM_FREQ):
			{
				step = ec11_get_step();
				if(step)
				{
					param_adjust(step);
					
					wave_set_freq(g_freq, N_POINTS);
					
					UI_value_update();			
				}
				break;
			}
			
			case(PARAM_AMPL):
			{
				step = ec11_get_step();
				if(step)
				{
					param_adjust(step);
					ampl_code = (uint16_t)(g_ampl / ampl_div());
					switch(g_wave)
					{
						case(WAVE_SIN): wave_build_sin(ampl_code);break;
						case(WAVE_SQU): wave_build_square(ampl_code, g_duty);break;
						
						case(WAVE_TRI): wave_build_triangle(ampl_code, g_duty);break;
						case(WAVE_SAW): wave_build_saw(ampl_code);break;
					}
					
					UI_value_update();			
				}
			break;
	
			}
			
			case(PARAM_DUTY):     // 调节占空比
			{
				step = ec11_get_step();
				if(step)
				{
					if(g_wave == WAVE_SQU)  // 方波
					{
						param_adjust(step);
						wave_build_square(g_ampl / ampl_div(), g_duty);
						UI_value_update();			
					}
					else if(g_wave == WAVE_TRI) // 三角波
					{
						param_adjust(step);
						wave_build_triangle(g_ampl / ampl_div(), g_duty);
						UI_value_update();
					}
				}
				break;
			}
		
			case(PARAM_WAVE):
			{
				step = ec11_get_step();
				if(step)
				{
					param_adjust(step);
					
					ampl_code = (uint16_t)(g_ampl / ampl_div());
					
					switch(g_wave)
					{
						
						
						case(WAVE_SIN): wave_build_sin(ampl_code);break;
						case(WAVE_SQU): wave_build_square(ampl_code, g_duty);break;
						case(WAVE_TRI): wave_build_triangle(ampl_code, g_duty);break;
						case(WAVE_SAW): wave_build_saw(ampl_code);break;
					}
					
					UI_wave_update();			
				}
				break;
			}
		}
		
		sweep_task();
		delay_ms(1);
	}
}

// 波形TIM中断函数
void TIM6_DAC_IRQHandler(void)
{
	if(TIM_GetFlagStatus(TIM6, TIM_IT_Update) != RESET)
	{
		TIM_ClearITPendingBit(TIM6, TIM_IT_Update);
		
		uint16_t idx = dds_next_index();
		
		TLV5618_CS_L(); // 拉低CS
		
		SPI_I2S_SendData(SPI1, 0XC000 | wave_buf[idx]);    // build函数里存的是12位数据到buf里
		while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET);
		
		TLV5618_CS_H(); // 拉高CS
		
		if(wave_idx >= N_POINTS)
			wave_idx = 0;
	}
}


// 旋钮中断函数
void EXTI15_10_IRQHandler(void)
{
	ec11_exti_B_isr();
}


void EXTI9_5_IRQHandler(void)
{
	ec11_exti_A_isr();
}


