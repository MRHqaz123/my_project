#ifndef 	KEY_H
#define 	KEY_H

#include "stm32f4xx.h"
#include "delay.h"


#define 	KEY0	GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0)
#define 	KEY1	GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_2)
#define 	KEY2	GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_3)
#define 	KEY3	GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4)


#define KEY_GPIO
// #define KEY_EXTI

#ifdef 	KEY_GPIO

int32_t key_scan(void);
void key_init(void);

#endif

#ifdef 	KEY_EXTI

extern volatile uint32_t key0_event_flag;
extern volatile uint32_t key1_event_flag;
extern volatile uint32_t key2_event_flag;
extern volatile uint32_t key3_event_flag;

void KEY_init(void);


#endif


#endif


