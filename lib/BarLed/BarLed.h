#ifndef BARLED_H
#define BARLED_H

#include <Arduino.h>

// Bar 8 LED lewat satu 74HC595 (materi minggu 3)
class BarLed {
public:
  void begin(uint8_t dataPin, uint8_t latchPin, uint8_t clockPin);
  void tampil(uint8_t persen);        // 0..100 -> 0..8 LED menyala
  void kedip(unsigned long now);      // semua LED berkedip (sensor rusak)

private:
  uint8_t _data = 0, _latch = 0, _clock = 0;
  uint8_t _terakhir = 0;
  bool _siap = false;
  unsigned long _tKedip = 0;
  bool _nyala = false;
  void kirim(uint8_t pola);
};

#endif