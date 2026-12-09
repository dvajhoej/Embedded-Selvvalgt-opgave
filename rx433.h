#ifndef RX433_H
#define RX433_H

#include <stdint.h> // RX480E: 8-bit tal til tid og signaler

void rx433_init(void);
uint8_t rx433_read(void);
char rx433_poll(uint16_t tick_10ms);
uint8_t rx433_state(void);

#endif
