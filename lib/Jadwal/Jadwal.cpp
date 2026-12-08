#include "Jadwal.h"

void Jadwal::set(uint8_t i, uint8_t jam, uint8_t menit, bool aktif) {
  if (i >= JML) return;
  // Reset penanda hanya jika jadwalnya benar-benar berubah, supaya mengubah
  // pengaturan lain pada menit yang sama tidak memicu jadwal dua kali
  if (_jam[i] != jam || _menit[i] != menit || _aktif[i] != aktif) {
    _jam[i] = jam;
    _menit[i] = menit;
    _aktif[i] = aktif;
    _terakhir[i] = 0xFFFF;
  }
}

bool Jadwal::cek(uint8_t jam, uint8_t menit, uint8_t hari) {
  bool tiba = false;
  uint16_t kunci = hari * 1440U + jam * 60U + menit;   // maksimal 46079, muat di 16 bit
  for (uint8_t i = 0; i < JML; i++) {
    if (_aktif[i] && _jam[i] == jam && _menit[i] == menit && _terakhir[i] != kunci) {
      _terakhir[i] = kunci;      // menit ini sudah dipakai, tidak menyala lagi
      tiba = true;
    }
  }
  return tiba;
}