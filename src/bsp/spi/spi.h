#ifndef __SPI_H
#define __SPI_H

#include "sys/sys.h"

extern SPI_HandleTypeDef hspi1;

void spi1_init(void);
uint8_t spi1_read_write_byte(uint8_t tx_data);
void spi1_set_speed(uint8_t speed);

#endif
