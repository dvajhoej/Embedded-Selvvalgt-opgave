/**
 * @file main.c
 * @author dvajh
 * @date 2026-12-07
 * @brief BordTennisKlub Board 10
 */
#include "config.h"     // ATmega328PB: CPU-clock på 16 MHz
#include "dht22.h"      // DHT22: Adgang til sensorens funktioner
#include <util/delay.h> // DHT22: Vent mellem aflæsninger

volatile int status = -1; // DHT22: -1 = venter, 0 = OK, 1 = timeout, 2 = checksumfejl
volatile int16_t temperature_tenths_c = 0;     // DHT22: Temperatur x 10
volatile uint16_t humidity_tenths_percent = 0; // DHT22: Luftfugtighed x 10

int main(void) {
  int16_t temperatur = 0;
  uint16_t luftfugtighed = 0;

  _delay_ms(2200); // DHT22: Vent over 2 sekunder efter opstart

  while (1) { // ATmega328PB: Hovedløkken
    status = dht22_read(&temperatur, &luftfugtighed);

    if (status == 0) { // DHT22: Gem kun en korrekt måling
      temperature_tenths_c = temperatur;
      humidity_tenths_percent = luftfugtighed;
    }

    _delay_ms(2200); // DHT22: Vent over 2 sekunder før næste aflæsning
  }
}
