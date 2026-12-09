/**
 * @file dht22.c
 * @author dvajh
 * @date 2026-12-07
 * @brief DHT22 - Temperatur og luftfugtighed
 */

#include "dht22.h"  // DHT22: Funktionsdeklarationer
#include "config.h" // IWYU pragma: keep - ATmega328PB: CPU-clock på 16 MHz
#include <avr/io.h> // ATmega328PB: Registre og pin-definitioner

#define DHT22_PIN (1 << PD6) // DHT22: DATA er tilsluttet PD6
#define TIMER_TICKS_PER_US (F_CPU / 8UL / 1000000UL) // Timer1: Ticks pr. µs
#define TIMEOUT_TICKS (300U * TIMER_TICKS_PER_US)    // DHT22: Timeout på 300 µs
#define ONE_BIT_TICKS (50U * TIMER_TICKS_PER_US) // DHT22: Grænse mellem 0 og 1

// DHT22: Vent på HIGH eller LOW med Timer1 som timeout
static uint8_t vent_paa_niveau(uint8_t high) {

  TCNT1 = 0; // Timer1: Nulstil tælleren

  while (((PIND & DHT22_PIN) != 0) != high) {

    if (TCNT1 > TIMEOUT_TICKS) {
      return 0; // DHT22: Timeout
    }
  }

  return 1; // DHT22: Det ønskede signalniveau blev registreret
}

// DHT22: Aflæs temperatur og luftfugtighed
int dht22_read(int16_t *temperature_tenths_c,
               uint16_t *humidity_tenths_percent) {

  uint8_t data[5] = {0};    // DHT22: 40 bits fordelt på 5 bytes
  uint16_t high_ticks;      // DHT22: Varighed af HIGH-signalet
  uint16_t raw_temperature; // DHT22: Temperatur før fortegnsbehandling

  // Timer1: Start tælleren ved 2 MHz
  TCCR1A = 0;
  TCCR1B = (1 << CS11); // Timer1: CPU-clock divideret med 8

  // DHT22: Send startsignal på PD6
  PORTD &= (uint8_t)~DHT22_PIN; // DHT22: Sæt DATA LOW
  DDRD |= DHT22_PIN;            // DHT22: Sæt PD6 som output

  TCNT1 = 0; // Timer1: Nulstil tælleren

  // DHT22: Vent 10 µs før kontrol af LOW
  while (TCNT1 < (10U * TIMER_TICKS_PER_US)) {
  }

  // DHT22: Kontrollér at DATA blev LOW
  if (PIND & DHT22_PIN) {
    DDRD &= (uint8_t)~DHT22_PIN; // DHT22: Skift PD6 til input
    PORTD |= DHT22_PIN;          // DHT22: Aktiver pull-up
    return 1;                    // DHT22: Fejl ved startsignal
  }

  // DHT22: Hold startsignalet LOW i 2 ms
  while (TCNT1 < (2000U * TIMER_TICKS_PER_US)) {
  }

  // DHT22: Frigiv DATA
  DDRD &= (uint8_t)~DHT22_PIN; // DHT22: Skift PD6 til input
  PORTD |= DHT22_PIN;          // DHT22: Aktiver intern pull-up

  // DHT22: Vent på HIGH efter frigivelse
  if (!vent_paa_niveau(1))
    return 1;

  // DHT22: Vent på sensorens første LOW
  if (!vent_paa_niveau(0))
    return 1;

  // DHT22: Vent på sensorens første HIGH
  if (!vent_paa_niveau(1))
    return 1;

  // DHT22: Vent på første databits LOW
  if (!vent_paa_niveau(0))
    return 1;

  // DHT22: Aflæs alle 40 bits
  for (uint8_t bit = 0; bit < 40; bit++) {

    // DHT22: Vent på den aktuelle bits HIGH-signal
    if (!vent_paa_niveau(1))
      return 1;

    // DHT22: Mål HIGH-pulsen. Kort puls er 0, lang puls er 1.
    TCNT1 = 0;
    while (PIND & DHT22_PIN) {
      if (TCNT1 > TIMEOUT_TICKS)
        return 1;
    }
    high_ticks = TCNT1;

    // DHT22: Flyt de tidligere bits én plads og tilføj den nye bit
    data[bit / 8] <<= 1;
    if (high_ticks > ONE_BIT_TICKS)
      data[bit / 8] |= 1;
  }

  // DHT22: Kontrollér checksum
  if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) {
    return 2; // DHT22: Checksumfejl
  }

  // DHT22: Beregn luftfugtighed fra byte 0 og 1
  *humidity_tenths_percent = (uint16_t)(((uint16_t)data[0] << 8) | data[1]);

  // DHT22: Beregn rå temperatur fra byte 2 og 3
  raw_temperature = (uint16_t)(((uint16_t)data[2] << 8) | data[3]);

  // DHT22: Fjern temperaturens fortegnsbit
  *temperature_tenths_c = (int16_t)(raw_temperature & 0x7FFF);

  // DHT22: Håndter negative temperaturer
  if (raw_temperature & 0x8000) {
    *temperature_tenths_c = -*temperature_tenths_c;
  }

  return 0; // DHT22: Målingen lykkedes
}
