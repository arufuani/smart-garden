#include "Tampilan.h"

// Karakter custom: kotak terisi 1 sampai 5 kolom piksel
static uint8_t blok[5][8] = {
  {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x00},
  {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00},
  {0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x00},
  {0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x00},
  {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x00}
};

void Tampilan::begin() {
  _lcd.init();
  _lcd.backlight();
  for (uint8_t i = 0; i < 5; i++) _lcd.createChar(i + 1, blok[i]);   // slot CGRAM 1-5
  _lcd.clear();
}

void Tampilan::tulis(uint8_t baris, const char *teks) {
  _lcd.setCursor(0, baris);
  uint8_t n = 0;
  while (teks[n] && n < 20) _lcd.print(teks[n++]);
  while (n++ < 20) _lcd.print(' ');     // hapus sisa karakter lama
}

// Format satu baris: "Label " (6) + bar (10) + " 45%" (4) = 20 karakter
void Tampilan::barisBar(uint8_t baris, const char *label, uint8_t persen) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%-6.6s", label);
  _lcd.setCursor(0, baris);
  _lcd.print(buf);
  bar(6, baris, persen);
  snprintf(buf, sizeof(buf), "%3d%%", (int)persen);
  _lcd.print(buf);
}

// Bar 10 karakter x 5 kolom piksel = 50 langkah (tiap langkah 2%)
void Tampilan::bar(uint8_t kolom, uint8_t baris, uint8_t persen) {
  _lcd.setCursor(kolom, baris);
  int terisi = persen / 2;
  for (uint8_t i = 0; i < 10; i++) {
    int sisa = terisi - i * 5;
    if (sisa >= 5)     _lcd.write((uint8_t)5);
    else if (sisa > 0) _lcd.write((uint8_t)sisa);
    else               _lcd.print(' ');
  }
}