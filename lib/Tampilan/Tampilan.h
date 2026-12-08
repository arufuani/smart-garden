#ifndef TAMPILAN_H
#define TAMPILAN_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

class Tampilan {
public:
  Tampilan(uint8_t alamat = 0x27) : _lcd(alamat, 20, 4) {}
  void begin();
  void tulis(uint8_t baris, const char *teks);
  void barisBar(uint8_t baris, const char *label, uint8_t persen);
  void bersihkan() { _lcd.clear(); }

private:
  LiquidCrystal_I2C _lcd;
  void bar(uint8_t kolom, uint8_t baris, uint8_t persen);
};

#endif