#ifndef SEGMEN7_H
#define SEGMEN7_H

#include <Arduino.h>

// 7-segment 4 digit, 2x 74HC595 cascade, refresh lewat Timer1 (minggu 7 dan 14)
class Segmen7 {
public:
  void begin(uint8_t dataPin, uint8_t latchPin, uint8_t clockPin);
  void angka(int nilai);            // 0..9999, nol di depan dipadamkan
  void teks(const char *t);         // 4 karakter: 0-9, '-', 'E', 'r', spasi
  void refresh();                   // dipanggil ISR Timer1 tiap 1 ms

private:
  volatile uint8_t *_rData = nullptr, *_rLatch = nullptr, *_rClock = nullptr;
  uint8_t _mData = 0, _mLatch = 0, _mClock = 0;
  volatile uint8_t _pola[4] = {0, 0, 0, 0};
  volatile uint8_t _digit = 0;
  void kirimByte(uint8_t b);
  uint8_t polaKarakter(char c) const;
};

extern Segmen7 segmen7;

#endif