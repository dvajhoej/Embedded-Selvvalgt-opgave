#include "scoreboard.h" // Scoreboard: Point og spillets tilstande
#include "led.h"        // LED: Ét lys for hvert point
#include "oled.h"       // OLED: Vis store point og vinder
#include "rx433.h"      // RX480E: Stabilt niveau på D-knappen
#include <avr/io.h>    // RX480E: PD5 er D0 på modtageren
#include <stdio.h>     // OLED: Omdan DHT22-tal til kort tekst

#define MAX_SCORE 5      // Bordtennistest: Spillet slutter ved fem point
#define RESET_TICKS 300  // RX480E: D holdt i 300 x 10 ms nulstiller
#define BLINK_TICKS 25   // LED: Vinderen blinker cirka hver 250 ms

extern volatile uint8_t oled_status; // OLED: Eksisterende fejlflag i main.c

volatile uint8_t scoreA = 0;
volatile uint8_t scoreB = 0;
volatile uint8_t winner = 0;
volatile GameState gameState = PLAYING;

static uint8_t blinkOn = 1;
static uint8_t dHeld = 0;
static uint16_t dPressedAt = 0;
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
  dHeld = 0;
  gameState = PLAYING;
  vis_stilling();
}

void scoreboard_init(void) {
  nulstil_spil();
}

// RX480E: A/B giver point, C trækker A fra, og D behandles ved slip.
void scoreboard_button(char knap, uint16_t nu) {
  uint8_t aendret = 0;

  if (knap == 'D') {
    dHeld = 1;
    dPressedAt = nu;
    return;
  }
  if (gameState != PLAYING)
    return; // Scoreboard: Point ændres ikke, når der er fundet en vinder

  if (knap == 'A' && scoreA < MAX_SCORE) {
    scoreA++;
    aendret = 1;
  } else if (knap == 'B' && scoreB < MAX_SCORE) {
    scoreB++;
    aendret = 1;
  } else if (knap == 'C' && scoreA > 0) {
    scoreA--;
    aendret = 1;
  }

  if (!aendret)
    return;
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
  // RX480E: Et langt D-tryk nulstiller; et kort tryk trækker B fra ved slip.
  if (dHeld) {
    if (rx433_state() & (1 << PD5)) {
      if ((uint16_t)(nu - dPressedAt) >= RESET_TICKS) {
        nulstil_spil();
        return;
      }
    } else {
      uint16_t varighed = (uint16_t)(nu - dPressedAt);
      dHeld = 0;
      if (varighed >= RESET_TICKS) {
        nulstil_spil();
        return;
      }
      if (gameState == PLAYING && scoreB > 0) {
        scoreB--;
        vis_stilling();
      }
    }
  }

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
