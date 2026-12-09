#include "led.h"     // LED: Funktioner til de to spilleres lamper
#include <avr/io.h> // ATmega328PB: Retning og niveau på portene

void led_init(void) {
  DDRB |= 0x1F;       // LED A1-A5: Data Direction Register B gør PB0-PB4 til output
  DDRC |= 0x0F;       // LED B1-B4: Data Direction Register C gør PC0-PC3 til output
  DDRD |= (1 << PD7); // LED B5: Data Direction Register D gør PD7 til output

  PORTB &= (uint8_t)~0x1F; // LED A: Port B Output Register slukker alle fem
  PORTC &= (uint8_t)~0x0F; // LED B: Port C Output Register slukker de første fire
  PORTD &= (uint8_t)~(1 << PD7); // LED B5: Port D Output Register slukker den sidste
}

void led_set(char spiller, uint8_t nummer, uint8_t taendt) {
  if (nummer < 1 || nummer > 5)
    return; // LED: Der findes kun nummer 1-5 for hver spiller

  if (spiller == 'A') {
    uint8_t maske = (uint8_t)(1 << (nummer - 1));
    if (taendt)
      PORTB |= maske; // LED A: HIGH tænder lampen via 330 ohm
    else
      PORTB &= (uint8_t)~maske; // LED A: LOW slukker lampen
  } else if (spiller == 'B') {
    uint8_t maske = (uint8_t)(1 << (nummer - 1));
    if (nummer == 5) {
      if (taendt)
        PORTD |= (1 << PD7); // LED B5: HIGH på PD7 tænder lampen
      else
        PORTD &= (uint8_t)~(1 << PD7); // LED B5: LOW på PD7 slukker lampen
    } else if (taendt) {
      PORTC |= maske; // LED B1-B4: HIGH tænder lampen
    } else {
      PORTC &= (uint8_t)~maske; // LED B1-B4: LOW slukker lampen
    }
  }
}

void led_show_count(char spiller, uint8_t antal) {
  if (antal > 5)
    antal = 5; // LED: Højst fem lamper kan være tændt

  for (uint8_t nummer = 1; nummer <= 5; nummer++)
    led_set(spiller, nummer, nummer <= antal);
}
