#include "BarLed.h"

void BarLed::begin(uint8_t dataPin, uint8_t latchPin, uint8_t clockPin) {
  _data = dataPin; _latch = latchPin; _clock = clockPin;
  pinMode(_data, OUTPUT);
  pinMode(_latch, OUTPUT);
  pinMode(_clock, OUTPUT);
  kirim(0);
}

void BarLed::kirim(uint8_t pola) {
  if (_siap && pola == _terakhir) return;   // tidak berubah, tidak perlu kirim
  digitalWrite(_latch, LOW);
  shiftOut(_data, _clock, MSBFIRST, pola);
  digitalWrite(_latch, HIGH);
  _terakhir = pola;
  _siap = true;
}

void BarLed::tampil(uint8_t persen) {
  if (persen > 100) persen = 100;
  uint8_t n = (persen * 8 + 50) / 100;      // dibulatkan: 0..8 LED
  uint8_t pola = (n >= 8) ? 0xFF : (uint8_t)((1 << n) - 1);   // n=3 -> 00000111
  kirim(pola);
}

void BarLed::kedip(unsigned long now) {
  if (now - _tKedip >= 300) {
    _tKedip = now;
    _nyala = !_nyala;
    kirim(_nyala ? 0xFF : 0x00);
  }
}