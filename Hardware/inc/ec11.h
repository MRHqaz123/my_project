#ifndef		EC11_H
#define		EC11_H

#include "stm32f4xx.h"
#include "delay.h"

/* 接线（见原理图）：H1-3 = A -> PA6，H1-2 = C -> GND，H1-1 = B -> PG9 */
#define EC11_A		GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_11)
#define EC11_B		GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6)
#define EC11_press	GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_5)

#define EC11_EDGES_PER_DETENT	4
#define	EC11_INVERT				0

extern volatile uint32_t g_ms;

void ec11_init(void);
void ec11_exti_A_isr(void);
void ec11_exti_B_isr(void);

int8_t ec11_get_step(void);
uint8_t ec11_press(void);
int16_t ec11_get_raw(void);
uint8_t ec11_press_event(void);

/* 调试用 */
uint8_t  ec11_get_state(void);
uint32_t ec11_get_edges(void);
uint8_t  ec11_get_lost(void);
int16_t  ec11_get_accum(void);


#endif
