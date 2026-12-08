#ifndef KONTROL_H
#define KONTROL_H

#include <Arduino.h>

enum StateSiram : uint8_t { ST_IDLE, ST_SIRAM, ST_COOLDOWN, ST_ERROR };
enum PenyebabError : uint8_t { ERR_NONE, ERR_TANDON, ERR_SENSOR, ERR_DARURAT, ERR_ALIRAN };
enum ModeKontrol : uint8_t { MODE_AUTO, MODE_JADWAL, MODE_MANUAL };

struct Masukan {
  int  tanahPersen;
  int  tandonPersen;
  bool tandonError;
  bool darurat;
  bool jadwalTiba;
  bool aliranAda;       // ada pulsa dari flow sensor baru-baru ini
};

class Kontrol {
public:
  void setSetpoint(int sp)       { _sp = constrain(sp, 0, 100); }
  void setHisterisis(int h)      { _h  = constrain(h, 0, 100); }
  void setDurasiSiramMaks(unsigned long ms) { _durSiram = ms; }
  void setCooldown(unsigned long ms)        { _durCool  = ms; }
  void setTandon(int minPersen, int pulihExtra) {
    _tandonMin = minPersen; _tandonPulih = pulihExtra;
  }
  void setCekAliran(bool aktif, unsigned long graceMs) {
    _cekAliran = aktif; _graceAliran = graceMs;
  }
  void setMode(ModeKontrol m) { if (m != _mode) { _mode = m; _tertunda = false; } }

  void update(const Masukan &m, unsigned long now);
  void konfirmasi()       { _konfirmasi = true; }
  void perintahMulai()    { _cmdMulai = true; }
  void perintahBerhenti() { _cmdStop = true; }

  StateSiram    state() const    { return _state; }
  PenyebabError penyebab() const { return _penyebab; }
  ModeKontrol   mode() const     { return _mode; }
  bool pompaOn() const           { return _state == ST_SIRAM; }
  int  batasBawah() const        { return _sp - _h / 2; }
  int  batasAtas() const         { return _sp + _h / 2; }
  int  setpoint() const          { return _sp; }
  int  histerisis() const        { return _h; }
  int  sisaDetik(unsigned long now) const;
  const char *alasanSelesai() const { return _alasan; }
  const char *pemicu() const        { return _pemicu; }
  uint8_t jumlahLewat() const       { return _lewat; }

  static const char *namaState(StateSiram s);
  static const char *namaMode(ModeKontrol m);

private:
  StateSiram    _state = ST_IDLE;
  PenyebabError _penyebab = ERR_NONE;
  ModeKontrol   _mode = MODE_AUTO;
  int _sp = 50, _h = 20;
  unsigned long _durSiram = 30000UL, _durCool = 10000UL;
  int _tandonMin = 10, _tandonPulih = 10;
  bool _cekAliran = false;
  unsigned long _graceAliran = 3000UL;
  unsigned long _tMulai = 0;
  bool _konfirmasi = false, _cmdMulai = false, _cmdStop = false, _tertunda = false;
  uint8_t _lewat = 0;
  const char *_alasan = "-";
  const char *_pemicu = "-";

  PenyebabError cekGangguan(const Masukan &m) const;
  void ke(StateSiram s, unsigned long now) { _state = s; _tMulai = now; }
  void mulaiSiram(const char *pemicu, unsigned long now) { _pemicu = pemicu; ke(ST_SIRAM, now); }
};

#endif