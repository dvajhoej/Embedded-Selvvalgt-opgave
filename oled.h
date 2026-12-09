#ifndef OLED_H
#define OLED_H

#include <stdint.h> // OLED: 8-bit tal til displayets side og fejlstatus

uint8_t oled_init(void);
uint8_t oled_clear(void);
uint8_t oled_text(uint8_t side, const char *tekst);
uint8_t oled_text_centered(uint8_t side, const char *tekst);
uint8_t oled_scoreboard(uint8_t scoreA, uint8_t scoreB);
uint8_t oled_winner(uint8_t winner);

#endif
