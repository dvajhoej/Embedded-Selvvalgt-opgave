#include "scoreboard.h" // Scoreboard: Point og spillets tilstande
#include "led.h"        // LED: Ét lys for hvert point
#include "oled.h"       // OLED: Vis store point og vinder
#include "rx433.h"      // RX480E: Stabile niveauer på C- og D-knappen
#include <avr/io.h>    // RX480E: PD4 og PD5 er D1 og D0 på modtageren
#include <stdio.h>     // OLED: Omdan DHT22-tal til kort tekst

#define MAX_SCORE 5       // Bordtennistest: Spillet slutter ved fem point
#define DOBBELT_TICKS 60  // RX480E: To korte C- eller D-tryk inden for 600 ms nulstiller
#define BLINK_TICKS 25    // LED: Vinderen blinker cirka hver 250 ms

extern volatile uint8_t oled_status; // OLED: Eksisterende fejlflag i main.c

volatile uint8_t scoreA = 0;
volatile uint8_t scoreB = 0;
volatile uint8_t winner = 0;
volatile GameState gameState = PLAYING;

static uint8_t blinkOn = 1;
static char minusHeld = 0;
static char minusVenter = 0;
static uint16_t minusSlapVed = 0;
static uint16_t lastBlink = 0;
static char sensorlinje[22] = "T:--.-C H:--.-%";

// Scoreboard: Vis point i LED-rækkerne og store cifre på OLED.
static void vis_stilling(void) {
  led_show_count('A', scoreA);
  led_show_count('B', scoreB);
  if (oled_status) {
    oled_status = oled_scoreboard(scoreA, scoreB);
    if (oled_status) oled_status = oled_text_centered(7, sensorlinje);
  }
}

// Scoreboard: Start et nyt spil og tegn det oprindelige OLED-layout igen.
static void nulstil_spil(void) {
  scoreA = 0;
  scoreB = 0;
  winner = 0;
  blinkOn = 1;
  minusHeld = 0;
  minusVenter = 0;
  gameState = PLAYING;
  vis_stilling();
}

void scoreboard_init(void) {
  nulstil_spil();
}

// RX480E: Et enkelt C- eller D-tryk trækker fra den tilsvarende spiller.
static void afslut_enkelt_minus(void) {
  char knap = minusVenter;
  minusVenter = 0;
  if (gameState == PLAYING) {
    if (knap == 'C' && scoreA > 0) {
      scoreA--;
      vis_stilling();
    } else if (knap == 'D' && scoreB > 0) {
      scoreB--;
      vis_stilling();
    }
  }
}

// RX480E: A/B giver point; C/D trækker fra eller nulstiller ved dobbelttryk.
void scoreboard_button(char knap, uint16_t nu) {
  if (knap == 'C' || knap == 'D') {
    if (minusVenter) {
      if (knap == minusVenter &&
          (uint16_t)(nu - minusSlapVed) < DOBBELT_TICKS) {
        nulstil_spil();
        return;
      }
      afslut_enkelt_minus();
    }
    minusHeld = knap;
    return;
  }
  if (minusVenter)
    afslut_enkelt_minus(); // Scoreboard: En anden knap afslutter enkelttrykket
  if (gameState != PLAYING)
    return; // Scoreboard: Point ændres ikke, når der er fundet en vinder

  if (knap == 'A' && scoreA < MAX_SCORE) {
    scoreA++;
  } else if (knap == 'B' && scoreB < MAX_SCORE) {
    scoreB++;
  } else {
    return;
  }
  vis_stilling();

  if (scoreA == MAX_SCORE || scoreB == MAX_SCORE) {
    winner = scoreA == MAX_SCORE ? 1 : 2;
    gameState = WINNER;
    blinkOn = 1;
    lastBlink = nu;
    if (oled_status) {
      oled_status = oled_winner(winner);
      if (oled_status) oled_status = oled_text_centered(7, sensorlinje);
    }
  }
}

void scoreboard_update(uint16_t nu) {
  // RX480E: Start ventetiden, når C eller D slippes.
  if (minusHeld) {
    uint8_t pin = minusHeld == 'C' ? PD4 : PD5;
    if (!(rx433_state() & (1 << pin))) {
      minusVenter = minusHeld;
      minusHeld = 0;
      minusSlapVed = nu;
    }
  }
  if (minusVenter && (uint16_t)(nu - minusSlapVed) >= DOBBELT_TICKS)
    afslut_enkelt_minus();

  if (gameState != WINNER)
    return;

  // LED: Blink kun vinderens point; modstanderens point bliver synlige.
  if ((uint16_t)(nu - lastBlink) >= BLINK_TICKS) {
    lastBlink = nu;
    blinkOn = !blinkOn;
    if (winner == 1)
      led_show_count('A', blinkOn ? scoreA : 0);
    else
      led_show_count('B', blinkOn ? scoreB : 0);
  }
}

void scoreboard_sensor(int sensor_status, int16_t temperatur, uint16_t fugt) {
  if (sensor_status == 0) {
    uint16_t absolut = temperatur < 0 ? (uint16_t)-temperatur : (uint16_t)temperatur;
    snprintf(sensorlinje, sizeof(sensorlinje), "T:%s%u.%uC H:%u.%u%%",
             temperatur < 0 ? "-" : "", absolut / 10, absolut % 10,
             fugt / 10, fugt % 10);
  } else if (sensor_status == 1) {
    snprintf(sensorlinje, sizeof(sensorlinje), "DHT22 TIMEOUT");
  } else {
    snprintf(sensorlinje, sizeof(sensorlinje), "DHT22 CHECKSUM");
  }
  if (oled_status)
    oled_status = oled_text_centered(7, sensorlinje); // OLED: Nederste side er fri i begge layout
}
