#ifndef LED_H
#define LED_H

#include <stdint.h> // LED: Tal til spillernummer og antal tændte lamper

void led_init(void);
void led_set(char spiller, uint8_t nummer, uint8_t taendt);
void led_show_count(char spiller, uint8_t antal);

#endif
