#ifndef JADWAL_H
#define JADWAL_H

#include <Arduino.h>

// Pencocok jadwal harian. Sengaja tidak memakai RTClib:
// jam, menit, dan tanggal dikirim lewat parameter.
class Jadwal {
public:
  static const uint8_t JML = 2;

  void set(uint8_t i, uint8_t jam, uint8_t menit, bool aktif);
  bool cek(uint8_t jam, uint8_t menit, uint8_t hari);   // true SEKALI per kecocokan

  bool    aktif(uint8_t i) const { return _aktif[i]; }
  uint8_t jam(uint8_t i) const   { return _jam[i]; }
  uint8_t menit(uint8_t i) const { return _menit[i]; }

private:
  uint8_t  _jam[JML]      = {0, 0};
  uint8_t  _menit[JML]    = {0, 0};
  bool     _aktif[JML]    = {false, false};
  uint16_t _terakhir[JML] = {0xFFFF, 0xFFFF};   // kunci hari+menit yang sudah menyala
};

#endif