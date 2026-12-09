
/**
 * @file dht22.h
 * @author dvajh
 * @date 2026-12-07
 * @brief DHT22 - Funktionsdeklarationer
 */

#ifndef DHT22_H
#define DHT22_H

#include <stdint.h> // DHT22: Datatyper med fast bitstørrelse

int dht22_read(int16_t *temperature_tenths_c,
               uint16_t *humidity_tenths_percent);

#endif
