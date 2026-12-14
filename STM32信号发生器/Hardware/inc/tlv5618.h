#ifndef TLV5618_H
#define TLV5618_H

#include "stm32f4xx.h"
#include "delay.h"

/* ---- DAC 片选：PG7 ---- */
#define TLV5618_CS_PORT     GPIOG
#define TLV5618_CS_PIN      GPIO_Pin_7
#define TLV5618_CS_H()      GPIO_SetBits(TLV5618_CS_PORT, TLV5618_CS_PIN)
#define TLV5618_CS_L()      GPIO_ResetBits(TLV5618_CS_PORT, TLV5618_CS_PIN)

/* ---- SPI1 上另一个从机：W25Q128 Flash，必须拉高不选中 ---- */

#define TLV5618_CTRL_A_FAST 0xC000u   /* 1 1 0 0 : 写 DAC A，快速模式 */
#define TLV5618_CTRL_B_FAST 0x4000u   /* 0 1 0 0 : 写 DAC B，快速模式 */
#define TLV5618_CTRL_A_SLOW 0x8000u   /* 1 0 0 0 : 写 DAC A，慢速模式 */
#define TLV5618_CTRL_B_SLOW 0x0000u   /* 0 0 0 0 : 写 DAC B，慢速模式 */

/* ============================================================
 * 输出换算（REF = 2.048V，内部 ×2 增益）
 *   V_OUT = 2 * REF * CODE / 4096 = 1mV * CODE       (0 ~ 4.095V)
 *   A0/S  = (V_OUT - 2.048V) * 2                     (-4.096V ~ +4.095V)
 *   CODE=2048 -> A0/S = 0V
 *   CODE=0    -> A0/S = -4.096V
 *   CODE=4095 -> A0/S = +4.095V
 * ============================================================ */
#define 	TLV5618_CODE_MAX    4095u
#define 	TLV5618_CODE_MID    2048u


void tlv5618_init(void);
void tlv5618_write_word(u16 word);
void tlv5618_writeA(u16 code);
void tlv5618_writeB(u16 code);

#endif /* __TLV5618_F407_H */









