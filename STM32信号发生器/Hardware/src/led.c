#include "led.h"

// 定义GPIO结构体对象
static GPIO_InitTypeDef GPIO_InitStructure;

void led_init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOF, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOF, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
	GPIO_Init(GPIOE, &GPIO_InitStructure);

	LED0_OFF;
	LED1_OFF;
	LED2_OFF;
	LED3_OFF;
}

void led0_toggle(void)
{
	GPIO_ToggleBits(GPIOF, GPIO_Pin_9);
}

void led1_toggle(void)
{
	GPIO_ToggleBits(GPIOF, GPIO_Pin_10);
}

void led2_toggle(void)
{
	GPIO_ToggleBits(GPIOE, GPIO_Pin_13);
}

void led3_toggle(void)
{
	GPIO_ToggleBits(GPIOE, GPIO_Pin_14);
}

void all_led_on(void)
{	
	LED0_ON;
	LED1_ON;
	LED2_ON;
	LED3_ON;	
}


void all_led_off(void)
{
	LED0_OFF;
	LED1_OFF;
	LED2_OFF;
	LED3_OFF;
}



