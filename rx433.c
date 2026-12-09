#include "rx433.h"   // RX480E: Aflæsning af fjernbetjeningens fire udgange
#include <avr/io.h> // ATmega328PB: Port D-registre og pin-definitioner

#define RX_MASK 0x3C // RX480E: PD2-PD5 er D3, D2, D1 og D0

static uint8_t stabilt_signal = 0; // RX480E: Godkendt niveau efter 20 ms

void rx433_init(void) {
  DDRD &= (uint8_t)~RX_MASK;  // RX480E: Data Direction Register D sætter PD2-PD5 som input
  PORTD &= (uint8_t)~RX_MASK; // RX480E: Slå interne pull-ups fra; modulet driver selv udgangene
}

uint8_t rx433_read(void) {
  return PIND & RX_MASK; // RX480E: Port D Input Pins læser D3-D0 på PD2-PD5
}

char rx433_poll(uint16_t tick_10ms) {
  static uint8_t sidste_raa = 0;
  static uint16_t skiftet_ved = 0;
  static uint8_t klar_til_tryk = 1;
  uint8_t raa = rx433_read();

  if (raa != sidste_raa) {
    sidste_raa = raa;
    skiftet_ved = tick_10ms;
  }

  if ((uint16_t)(tick_10ms - skiftet_ved) < 2)
    return 0; // RX480E: Kræv 20 ms stabilt signal før et tastetryk godkendes

  if (raa == stabilt_signal)
    return 0; // RX480E: Et uændret niveau giver ingen ny hændelse
  stabilt_signal = raa;

  if (stabilt_signal == 0) {
    klar_til_tryk = 1; // RX480E: Næste tryk kan først registreres efter frigivelse
    return 0;
  }

  if (!klar_til_tryk)
    return 0; // RX480E: Vedvarende HIGH og korte gentagelser tælles én gang

  klar_til_tryk = 0;
  if (raa & (1 << PD2)) return 'A'; // RX480E: D3 på PD2
  if (raa & (1 << PD3)) return 'B'; // RX480E: D2 på PD3
  if (raa & (1 << PD4)) return 'C'; // RX480E: D1 på PD4
  if (raa & (1 << PD5)) return 'D'; // RX480E: D0 på PD5
  return 0;
}

uint8_t rx433_state(void) {
  return stabilt_signal; // RX480E: Brug det stabile niveau til langt D-tryk
}
