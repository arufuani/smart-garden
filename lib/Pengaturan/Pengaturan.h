#ifndef PENGATURAN_H
#define PENGATURAN_H

#include <Arduino.h>

const int SP_MIN = 10,  SP_MAX = 90;
const int H_MIN  = 10,  H_MAX  = 60;
const int DUR_MIN = 5,  DUR_MAX = 600;   // detik
const int CD_MIN  = 5,  CD_MAX  = 300;   // detik

inline bool bandSah(int sp, int h) {
  return (sp - h / 2 >= 0) && (sp + h / 2 <= 100);
}

struct Pengaturan {
  uint8_t  magic;
  int16_t  sp;          // %
  int16_t  h;           // %
  uint16_t durSiram;    // detik
  uint16_t cooldown;    // detik
  uint8_t  mode;        // 0 AUTO, 1 JADWAL, 2 MANUAL
  uint8_t  jam[2];
  uint8_t  menit[2];
  uint8_t  aktif[2];
  uint8_t  cek;         // checksum XOR
};

class Penyimpanan {
public:
  static bool muat(Pengaturan &p);
  static void simpan(Pengaturan &p);
private:
  static uint8_t hitungCek(const Pengaturan &p);
};

#endif