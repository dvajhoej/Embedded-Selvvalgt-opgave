#include "oled.h"   // OLED: Tekstfunktioner til SSD1306
#include "config.h" // OLED: CPU-clock til I2C-hastighed
#include <avr/io.h> // ATmega328PB: TWI0-registre på PC4 og PC5

#define OLED_ADRESSE 0x3C // SSD1306: 7-bit I2C-adresse på mange moduler
#define TWI_VENT 30000U   // OLED: Øvre grænse for ventetid ved manglende svar

// TWI0: TWCR0 = Two-Wire Interface Control Register 0, styrer I2C-bussen.
// TWINT = Two-Wire Interrupt Flag, sættes når en handling er færdig.
// TWSTA = Two-Wire Start Condition, starter en I2C-overførsel.
// TWSTO = Two-Wire Stop Condition, afslutter en I2C-overførsel.
// TWEN = Two-Wire Enable, aktiverer ATmega328PB's hardware-I2C.
// TWDR0 = Two-Wire Data Register 0, indeholder næste adresse eller byte.
// TWSR0 = Two-Wire Status Register 0, viser ACK og fejl efter en byte.
// TWBR0 = Two-Wire Bit Rate Register 0, bestemmer clockfarten på SCL.

// OLED: Skrifttypen bruger fem kolonner pr. tegn og én tom kolonne som
// mellemrum.
static const uint8_t tal[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E}};

static const uint8_t bogstaver[26][5] = {
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36},
    {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01},
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F},
    {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01},
    {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F},
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06},
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46},
    {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F},
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
    {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}};

// TWI0: Vent på at Two-Wire Interface har afsluttet en bus-handling.
static uint8_t twi_faerdig(void) {
  uint16_t forsog = TWI_VENT;
  while (!(TWCR0 & (1 << TWINT)) && forsog)
    forsog--;
  return forsog != 0; // OLED: Fejl hvis bus eller modul ikke svarer
}

// TWI0: Start en I2C-skrivning og send adresse samt kontrolbyte.
static uint8_t twi_start(uint8_t kontrol) {
  TWCR0 = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
  if (!twi_faerdig() || (TWSR0 & 0xF8) != 0x08)
    return 0;

  TWDR0 = (OLED_ADRESSE << 1); // OLED: 7-bit adresse efterfulgt af skrivebit 0
  TWCR0 = (1 << TWINT) | (1 << TWEN);
  if (!twi_faerdig() || (TWSR0 & 0xF8) != 0x18)
    return 0;

  TWDR0 = kontrol; // SSD1306: 0x00 betyder kommando, 0x40 betyder billeddata
  TWCR0 = (1 << TWINT) | (1 << TWEN);
  return twi_faerdig() && (TWSR0 & 0xF8) == 0x28;
}

// TWI0: Send en byte og kontrollér at OLED kvitterer med ACK.
static uint8_t twi_send(uint8_t byte) {
  TWDR0 = byte;
  TWCR0 = (1 << TWINT) | (1 << TWEN);
  return twi_faerdig() && (TWSR0 & 0xF8) == 0x28;
}

static void twi_stop(void) {
  TWCR0 = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN); // TWI0: Frigiv I2C-bussen
  uint16_t forsog = TWI_VENT;
  while ((TWCR0 & (1 << TWSTO)) && forsog)
    forsog--; // OLED: Vent kort på STOP før næste kommando
}

static uint8_t oled_kommando(uint8_t kommando) {
  uint8_t ok = twi_start(0x00);
  if (ok)
    ok = twi_send(kommando);
  twi_stop();
  return ok;
}

uint8_t oled_init(void) {
  // OLED: PC4/SDA0 og PC5/SCL0 styres af TWI0; eksterne I2C-pull-ups kræves.
  DDRC &= (uint8_t)~((1 << PC4) | (1 << PC5));
  PORTC &= (uint8_t)~((1 << PC4) | (1 << PC5));
  TWSR0 = 0; // TWI Status Register 0: Prescaler sættes til 1
  TWBR0 = (uint8_t)((F_CPU / 100000UL - 16UL) /
                    2UL); // TWI Bit Rate Register 0: 100 kHz SCL
  TWCR0 = (1 << TWEN);    // TWI Control Register 0: Enable hardware-I2C

  // SSD1306: Sluk, sæt 128x64 og intern charge pump, vælg sideadressering,
  // tænd.
  static const uint8_t start[] = {0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00,
                                  0x40, 0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8,
                                  0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB,
                                  0x40, 0xA4, 0xA6, 0xAF};
  for (uint8_t i = 0; i < sizeof(start); i++) {
    if (!oled_kommando(start[i]))
      return 0; // OLED: Et manglende I2C-svar vises i oled_status i main.c
  }
  return oled_clear();
}

uint8_t oled_clear(void) {
  for (uint8_t side = 0; side < 8; side++) {
    if (!oled_text(side, ""))
      return 0;
  }
  return 1;
}

static uint8_t oled_tekst_med_margen(uint8_t side, const char *tekst,
                                     uint8_t venstre) {
  if (side > 7 || tekst == 0)
    return 0; // SSD1306: 64 pixel giver otte sider på hver otte pixel

  // SSD1306: Vælg side og første kolonne i displayets RAM.
  if (!oled_kommando((uint8_t)(0xB0 | side)) || !oled_kommando(0x00) ||
      !oled_kommando(0x10))
    return 0;

  uint8_t ok = twi_start(0x40); // SSD1306: Efter 0x40 følger pixeldata
  uint8_t kolonne = 0;
  while (ok && kolonne < venstre) {
    ok = twi_send(0); // OLED: Tomme pixel før den centrerede tekst
    kolonne++;
  }
  while (ok && *tekst && kolonne <= 122) {
    const uint8_t *tegn = 0;
    char c = *tekst++;
    if (c >= '0' && c <= '9')
      tegn = tal[c - '0'];
    if (c >= 'A' && c <= 'Z')
      tegn = bogstaver[c - 'A'];

    for (uint8_t x = 0; x < 5 && ok; x++) {
      uint8_t pixel = tegn ? tegn[x] : 0;
      if (c == ':' && x == 2)
        pixel = 0x36;
      if (c == '.' && x == 2)
        pixel = 0x60;
      if (c == '-' && x == 2)
        pixel = 0x08;
      if (c == '%' && x == 0)
        pixel = 0x63;
      if (c == '%' && x == 1)
        pixel = 0x13;
      if (c == '%' && x == 2)
        pixel = 0x08;
      if (c == '%' && x == 3)
        pixel = 0x64;
      if (c == '%' && x == 4)
        pixel = 0x63;
      ok = twi_send(pixel);
    }
    if (ok)
      ok = twi_send(0); // OLED: Tom kolonne mellem tegn
    kolonne += 6;
  }

  while (ok && kolonne < 128) {
    ok = twi_send(0); // OLED: Fjern rester fra forrige tekst på samme linje
    kolonne++;
  }
  twi_stop();
  return ok;
}

uint8_t oled_text(uint8_t side, const char *tekst) {
  return oled_tekst_med_margen(side, tekst, 0);
}

uint8_t oled_text_centered(uint8_t side, const char *tekst) {
  if (tekst == 0)
    return 0;
  uint8_t antal = 0;
  while (tekst[antal] && antal < 21)
    antal++; // OLED: Et tegn er seks pixel bredt; højst 21 tegn kan være på
             // linjen
  uint8_t venstre = (uint8_t)((128 - antal * 6) / 2);
  return oled_tekst_med_margen(side, tekst, venstre);
}

// OLED: Én side med 128 kolonner er nok til at tegne det gamle store layout.
static uint8_t sidebuffer[128];

static void ryd_sidebuffer(void) {
  for (uint8_t x = 0; x < 128; x++)
    sidebuffer[x] = 0;
}

// OLED: Tegn 5x7-tekst i valgt størrelse, men kun på den aktuelle side.
static void tegn_tekst(const char *tekst, uint8_t x, uint8_t y,
                       uint8_t storrelse, uint8_t side) {
  while (*tekst) {
    const uint8_t *tegn = 0;
    char c = *tekst++;
    if (c >= '0' && c <= '9')
      tegn = tal[c - '0'];
    if (c >= 'A' && c <= 'Z')
      tegn = bogstaver[c - 'A'];

    if (tegn) {
      for (uint8_t kolonne = 0; kolonne < 5; kolonne++) {
        for (uint8_t raekke = 0; raekke < 7; raekke++) {
          if (!(tegn[kolonne] & (1 << raekke)))
            continue; // OLED: Et nulbit er en slukket pixel
          for (uint8_t dx = 0; dx < storrelse; dx++) {
            for (uint8_t dy = 0; dy < storrelse; dy++) {
              uint16_t px = (uint16_t)x + (uint16_t)kolonne * storrelse + dx;
              uint16_t py = (uint16_t)y + (uint16_t)raekke * storrelse + dy;
              if (px < 128 && py < 64 && py / 8 == side)
                sidebuffer[px] |= (uint8_t)(1 << (py % 8));
            }
          }
        }
      }
    }
    x = (uint8_t)(x + 6 * storrelse); // OLED: Sjette kolonne er mellemrum
  }
}

static uint8_t send_side(uint8_t side) {
  if (!oled_kommando((uint8_t)(0xB0 | side)) || !oled_kommando(0x00) ||
      !oled_kommando(0x10))
    return 0;

  uint8_t ok = twi_start(0x40); // SSD1306: Send de 128 pixelkolonner som data
  for (uint8_t x = 0; x < 128 && ok; x++)
    ok = twi_send(sidebuffer[x]);
  twi_stop();
  return ok;
}

uint8_t oled_scoreboard(uint8_t scoreA, uint8_t scoreB) {
  char a[] = {(char)('0' + scoreA), '\0'};
  char b[] = {(char)('0' + scoreB), '\0'};

  for (uint8_t side = 0; side < 8; side++) {
    ryd_sidebuffer();
    // OLED: Placering og størrelse følger det oprindelige scoreboard-layout.
    // tegn_tekst("BORDTENNIS", 34, 0, 1, side);
    tegn_tekst("SPILLER 1", 5, 0, 1, side);
    tegn_tekst("SPILLER 2", 70, 0, 1, side);
    tegn_tekst(a, 21, 16, 4, side);
    tegn_tekst(b, 86, 16, 4, side);
    if (!send_side(side))
      return 0;
  }
  return 1;
}

uint8_t oled_winner(uint8_t winner) {
  char nummer[] = {(char)('0' + winner), '\0'};

  for (uint8_t side = 0; side < 8; side++) {
    ryd_sidebuffer();
    // OLED: Stor vinder som i det gamle projekt; nederste side er fri til
    // DHT22.
    tegn_tekst("SPILLER", 43, 0, 1, side);
    tegn_tekst(nummer, 54, 18, 4, side);
    tegn_tekst("VINDER", 46, 48, 1, side);
    if (!send_side(side))
      return 0;
  }
  return 1;
}
