#ifndef		AT24CXX_H
#define 	AT24CXX_H

#include "stm32f4xx.h"
#include "sys.h"


void iic_init(void);
void sda_mode(uint32_t mode);
void iic_start(void);
void iic_stop(void);
void iic_send_byte(uint8_t byte);
uint8_t iic_wait_ack(void);
uint8_t iic_recv_byte(void);
void iic_send_ack(uint8_t ack);
void at24cxx_init(void);
void at24cxx_page_write(uint8_t addr, uint8_t *buf, uint32_t size);
void at24cxx_random_read(uint8_t addr, uint8_t *buf, uint32_t size);










#endif


