#ifndef 	LED_H
#define		LED_H

#include "stm32f4xx.h"

#define 	LED0_ON 	GPIO_ResetBits(GPIOF, GPIO_Pin_9)
#define 	LED1_ON 	GPIO_ResetBits(GPIOF, GPIO_Pin_10)
#define 	LED2_ON 	GPIO_ResetBits(GPIOE, GPIO_Pin_13)
#define 	LED3_ON 	GPIO_ResetBits(GPIOE, GPIO_Pin_14)
	
#define 	LED0_OFF 	GPIO_SetBits(GPIOF, GPIO_Pin_9)
#define 	LED1_OFF 	GPIO_SetBits(GPIOF, GPIO_Pin_10)
#define 	LED2_OFF 	GPIO_SetBits(GPIOE, GPIO_Pin_13)
#define 	LED3_OFF 	GPIO_SetBits(GPIOE, GPIO_Pin_14)


void led_init(void);
void all_led_on(void);
void all_led_off(void);
void led0_toggle(void);
void led1_toggle(void);
void led2_toggle(void);
void led3_toggle(void);


#endif
