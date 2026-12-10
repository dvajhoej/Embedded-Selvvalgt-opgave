/**
 * @file main.c
 * @author dvajh
 * @date 2026-12-07
 * @brief BordTennisKlub Board 10
 */
#include "config.h"     // ATmega328PB: CPU-clock på 16 MHz
#include "dht22.h"      // DHT22: Adgang til sensorens funktioner
#include "led.h"        // LED: Test af spillernes lamper
#include "oled.h"       // OLED: Tekst på SSD1306-displayet
#include "rx433.h"      // RX480E: Aflæs fjernbetjeningens knapper
#include "scoreboard.h" // Scoreboard: Point, vinder og nulstilling
#include <avr/interrupt.h> // Timer2: Interrupt til 10 ms tidsbase
#include <avr/io.h>        // ATmega328PB: Timer2-registre
#include <util/atomic.h>   // Timer2: Læs 16-bit tid uden afbrydelse midt i tallet

volatile int status = -1; // DHT22: -1 = venter, 0 = OK, 1 = timeout, 2 = checksumfejl
volatile int16_t temperature_tenths_c = 0;     // DHT22: Temperatur x 10
volatile uint16_t humidity_tenths_percent = 0; // DHT22: Luftfugtighed x 10
volatile uint8_t oled_status = 0; // OLED: 1 = displayet svarer på I2C, 0 = fejl
volatile char seneste_knap = '-'; // RX480E: Sidste registrerede knap i Watch
volatile uint16_t tick_10ms = 0; // Timer2: 16-bit tid til D-knappens 3 sekunder

// ISR = Interrupt Service Routine: Timer2 øger tiden uden at standse hovedløkken.
ISR(TIMER2_COMPA_vect) { // Timer2 Compare Match A: Kør cirka hver 10 ms
  tick_10ms++;
}

int main(void) {
  int16_t temperatur = 0;
  uint16_t luftfugtighed = 0;
  uint16_t sidste_maaletid = 0;

  led_init();   // LED: Sæt alle ti lamper som output og sluk dem
  rx433_init(); // RX480E: Sæt de fire digitale knapledninger som input
  oled_status = oled_init(); // SSD1306: Start TWI0 og ryd displayet
  scoreboard_init(); // Scoreboard: Gendan gemte point og en eventuel vinder fra EEPROM

  // Timer2: WGM21 = Waveform Generation Mode 2 bit 1, vælger CTC.
  // CS22-CS20 = Clock Select 2, deler CPU-clock med 1024.
  // OCIE2A = Output Compare Interrupt Enable 2 A, aktiverer afbrydelsen.
  // Timer2: Clear Timer on Compare Match (CTC), 156 trin ved 16 MHz / 1024.
  TCCR2A = (1 << WGM21); // Timer/Counter Control Register 2 A: CTC-tilstand
  TCCR2B = (1 << CS22) | (1 << CS21) | (1 << CS20); // Register 2 B: Prescaler 1024
  OCR2A = 155; // Output Compare Register 2 A: 156 tællinger er cirka 10 ms
  TIMSK2 = (1 << OCIE2A); // Timer Interrupt Mask Register 2: Tillad compare-interrupt
  sei(); // Set Interrupt Enable: Start Timer2-interrupts

  while (1) { // ATmega328PB: Hovedløkken
    uint16_t nu;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { nu = tick_10ms; }
    char knap = rx433_poll(nu); // RX480E: Poll ofte mellem OLED- og DHT22-kald
    if (knap) {
      seneste_knap = knap;
      scoreboard_button(knap, nu); // Scoreboard: A/B plus, C minus A, D minus B/reset
    }

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { nu = tick_10ms; }
    scoreboard_update(nu); // Scoreboard: Håndter D-slip og vinderens LED-blink

    // DHT22: 220 gange cirka 10 ms giver over 2 sekunder mellem målinger.
    if ((uint16_t)(nu - sidste_maaletid) < 220)
      continue;
    sidste_maaletid = nu;
    cli(); // Clear Interrupt Enable: Timer2 må ikke forstyrre DHT22-pulserne
    status = dht22_read(&temperatur, &luftfugtighed);
    sei(); // Set Interrupt Enable: Timer2 fortsætter efter DHT22-aflæsning

    if (status == 0) { // DHT22: Gem kun en korrekt måling
      temperature_tenths_c = temperatur;
      humidity_tenths_percent = luftfugtighed;
    }
    scoreboard_sensor(status, temperatur, luftfugtighed);
  }
}
