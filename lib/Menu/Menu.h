#ifndef MENU_H
#define MENU_H

#include <Arduino.h>
#include <Pengaturan.h>
#include <Tampilan.h>

enum ModeMenu : uint8_t { MN_MONITOR, MN_LOGIN, MN_DAFTAR, MN_EDIT, MN_KUNCI };

class Menu {
public:
  void begin(Pengaturan *aktif, const Pengaturan &bawaan, const char *password);
  bool tangani(char key, unsigned long now);   // true jika pengaturan berubah
  void update(unsigned long now);
  void paksaKeluar();
  bool aktif() const { return _mode != MN_MONITOR; }
  void tampilkan(Tampilan &t, unsigned long now);
  bool ambilJamBaru(uint8_t &jam, uint8_t &menit);   // true sekali setelah "Set jam"

private:
  static const uint8_t JML_ITEM = 10;

  Pengaturan *_p = nullptr;
  Pengaturan  _def;
  const char *_password = "";
  ModeMenu    _mode = MN_MONITOR;
  uint8_t     _idx = 0;
  char        _buf[10];
  uint8_t     _len = 0;
  uint8_t     _salah = 0;
  char        _pesan[21];
  unsigned long _tPesan = 0, _tAktif = 0, _tKunci = 0;
  bool        _jamBaru = false;
  uint8_t     _jamH = 0, _jamM = 0;

  void keMonitor();
  void setPesan(const char *teks, unsigned long now);
  void nilaiItem(uint8_t i, char *out, size_t n) const;
  bool cekNilai(uint8_t item, int v, unsigned long now);
  void simpanNilai(uint8_t item, int v);
  void tambahDigit(char k, uint8_t maks);
  void hapusDigit();
  void tombolLogin(char k, unsigned long now);
  bool tombolDaftar(char k, unsigned long now);
  bool tombolEdit(char k, unsigned long now);
};

#endif