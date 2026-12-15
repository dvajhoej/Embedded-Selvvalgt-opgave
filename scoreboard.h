#ifndef SCOREBOARD_H
#define SCOREBOARD_H

#include <stdint.h> // Scoreboard: 8-bit point og 16-bit tid

typedef enum { PLAYING, WINNER } GameState;

extern volatile uint8_t scoreA;
extern volatile uint8_t scoreB;
extern volatile uint8_t winner;
extern volatile GameState gameState;
extern volatile uint8_t eeprom_opstart;    // EEPROM: Den rå byte ved opstart
extern volatile uint8_t eeprom_senest;     // EEPROM: Seneste byte læst tilbage
extern volatile uint8_t eeprom_skrivefejl; // EEPROM: 1 hvis gemningens læsekontrol fejlede

void scoreboard_init(void);
void scoreboard_button(char knap, uint16_t nu);
void scoreboard_update(uint16_t nu);
void scoreboard_sensor(int sensor_status, int16_t temperatur, uint16_t fugt);

#endif
