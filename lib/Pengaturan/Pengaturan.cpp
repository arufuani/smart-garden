#include "Pengaturan.h"
#include <EEPROM.h>
#include <stddef.h>

static const uint8_t MAGIC  = 0xA5;
static const int     ALAMAT = 0;

uint8_t Penyimpanan::hitungCek(const Pengaturan &p) {
  const uint8_t *b = (const uint8_t *)&p;
  uint8_t c = 0;
  for (size_t i = 0; i < offsetof(Pengaturan, cek); i++) c ^= b[i];
  return c;
}

bool Penyimpanan::muat(Pengaturan &p) {
  Pengaturan t;
  EEPROM.get(ALAMAT, t);
  if (t.magic != MAGIC)       return false;
  if (t.cek != hitungCek(t))  return false;
  if (t.sp < SP_MIN || t.sp > SP_MAX)                 return false;
  if (t.h < H_MIN || t.h > H_MAX)                     return false;
  if (t.durSiram < DUR_MIN || t.durSiram > DUR_MAX)   return false;
  if (t.cooldown < CD_MIN || t.cooldown > CD_MAX)     return false;
  if (!bandSah(t.sp, t.h))                            return false;
  if (t.mode > 2)                                     return false;
  for (uint8_t i = 0; i < 2; i++) {
    if (t.jam[i] > 23 || t.menit[i] > 59 || t.aktif[i] > 1) return false;
  }
  p = t;
  return true;
}

void Penyimpanan::simpan(Pengaturan &p) {
  p.magic = MAGIC;
  p.cek = hitungCek(p);
  EEPROM.put(ALAMAT, p);
}