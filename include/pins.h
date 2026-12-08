#pragma once
#include <Arduino.h>

// Sensor
const uint8_t PIN_SOIL = A0;
const uint8_t PIN_TRIG = 39;
const uint8_t PIN_ECHO = 40;

// Input
const uint8_t PIN_STOP = 2;    // INT, tombol darurat

// Output
const uint8_t PIN_BUZ  = 9;
// PORTL: PL0 = relay pompa (49), PL1 = hijau (48), PL2 = kuning (47), PL3 = merah (46)

// Bar level tandon (74HC595)
const uint8_t PIN_595_DS    = 30;
const uint8_t PIN_595_LATCH = 31;
const uint8_t PIN_595_CLK   = 32;

const uint8_t PIN_FLOW = 3;     // INT5, sensor aliran

// 7-segment 4 digit (2x 74HC595 cascade)
const uint8_t PIN_7S_DS    = 33;
const uint8_t PIN_7S_LATCH = 34;
const uint8_t PIN_7S_CLK   = 35;