#include "Menu.h"

enum { IT_SP, IT_H, IT_DUR, IT_CD, IT_MODE, IT_J1, IT_J2, IT_JAM, IT_RESET, IT_KELUAR };

static const char *NAMA[10] = {
  "Setpoint", "Histerisis", "Durasi siram", "Cooldown", "Mode",
  "Jadwal 1", "Jadwal 2", "Set jam", "Reset default", "Keluar"
};
static const char *NAMA_MODE[3] = { "AUTO", "JADWAL", "MANUAL" };

static bool itemAngka(uint8_t i) { return i <= IT_CD; }
static bool itemWaktu(uint8_t i) { return i >= IT_J1 && i <= IT_JAM; }

void Menu::begin(Pengaturan *aktif, const Pengaturan &bawaan, const char *password) {
  _p = aktif;
  _def = bawaan;
  _password = password;
  keMonitor();
}

void Menu::setPesan(const char *teks, unsigned long now) {
  strncpy(_pesan, teks, 20);
  _pesan[20] = 0;
  _tPesan = now;
}

void Menu::keMonitor() {
  _mode = MN_MONITOR;
  _len = 0;
  _buf[0] = 0;
  _pesan[0] = 0;
}

void Menu::paksaKeluar() { keMonitor(); }

bool Menu::ambilJamBaru(uint8_t &jam, uint8_t &menit) {
  if (!_jamBaru) return false;
  _jamBaru = false;
  jam = _jamH;
  menit = _jamM;
  return true;
}

void Menu::tambahDigit(char k, uint8_t maks) {
  if (_len < maks) { _buf[_len++] = k; _buf[_len] = 0; }
}

void Menu::hapusDigit() {
  if (_len > 0) _buf[--_len] = 0;
}

void Menu::nilaiItem(uint8_t i, char *out, size_t n) const {
  switch (i) {
    case IT_SP:   snprintf(out, n, "%d%%", _p->sp); break;
    case IT_H:    snprintf(out, n, "%d%%", _p->h); break;
    case IT_DUR:  snprintf(out, n, "%u dtk", _p->durSiram); break;
    case IT_CD:   snprintf(out, n, "%u dtk", _p->cooldown); break;
    case IT_MODE: snprintf(out, n, "%s", NAMA_MODE[_p->mode]); break;
    case IT_J1:
    case IT_J2: {
      uint8_t s = i - IT_J1;
      if (_p->aktif[s]) snprintf(out, n, "%02d:%02d", _p->jam[s], _p->menit[s]);
      else              snprintf(out, n, "OFF");
      break;
    }
    default: out[0] = 0;
  }
}

bool Menu::cekNilai(uint8_t item, int v, unsigned long now) {
  char m[21];
  switch (item) {
    case IT_SP:
      if (v < SP_MIN || v > SP_MAX) {
        snprintf(m, sizeof m, "Rentang %d-%d", SP_MIN, SP_MAX); setPesan(m, now); return false;
      }
      if (!bandSah(v, _p->h)) { setPesan("Band di luar 0-100", now); return false; }
      return true;
    case IT_H:
      if (v < H_MIN || v > H_MAX) {
        snprintf(m, sizeof m, "Rentang %d-%d", H_MIN, H_MAX); setPesan(m, now); return false;
      }
      if (!bandSah(_p->sp, v)) { setPesan("Band di luar 0-100", now); return false; }
      return true;
    case IT_DUR:
      if (v < DUR_MIN || v > DUR_MAX) {
        snprintf(m, sizeof m, "Rentang %d-%d", DUR_MIN, DUR_MAX); setPesan(m, now); return false;
      }
      return true;
    case IT_CD:
      if (v < CD_MIN || v > CD_MAX) {
        snprintf(m, sizeof m, "Rentang %d-%d", CD_MIN, CD_MAX); setPesan(m, now); return false;
      }
      return true;
  }
  return false;
}

void Menu::simpanNilai(uint8_t item, int v) {
  switch (item) {
    case IT_SP:  _p->sp = v; break;
    case IT_H:   _p->h = v; break;
    case IT_DUR: _p->durSiram = v; break;
    case IT_CD:  _p->cooldown = v; break;
  }
  Penyimpanan::simpan(*_p);
}

bool Menu::tangani(char k, unsigned long now) {
  if (!k) return false;
  _tAktif = now;
  bool berubah = false;
  switch (_mode) {
    case MN_MONITOR:
      if (k == '*') { _mode = MN_LOGIN; _len = 0; _buf[0] = 0; _pesan[0] = 0; }
      break;
    case MN_LOGIN:  tombolLogin(k, now); break;
    case MN_DAFTAR: berubah = tombolDaftar(k, now); break;
    case MN_EDIT:   berubah = tombolEdit(k, now); break;
    case MN_KUNCI:  break;
  }
  return berubah;
}

void Menu::tombolLogin(char k, unsigned long now) {
  if (k >= '0' && k <= '9') tambahDigit(k, 8);
  else if (k == '*') hapusDigit();
  else if (k == 'D') keMonitor();
  else if (k == '#') {
    if (strcmp(_buf, _password) == 0) {
      _salah = 0; _len = 0; _buf[0] = 0;
      _mode = MN_DAFTAR; _idx = 0;
      setPesan("Login berhasil", now);
    } else {
      _salah++; _len = 0; _buf[0] = 0;
      if (_salah >= 3) {
        _salah = 0; _mode = MN_KUNCI; _tKunci = now;
      } else {
        char m[21];
        snprintf(m, sizeof m, "Salah! sisa %dx", 3 - _salah);
        setPesan(m, now);
      }
    }
  }
}

bool Menu::tombolDaftar(char k, unsigned long now) {
  if (k == 'A') _idx = (_idx + JML_ITEM - 1) % JML_ITEM;
  else if (k == 'B') _idx = (_idx + 1) % JML_ITEM;
  else if (k == 'D') keMonitor();
  else if (k == '#') {
    if (itemAngka(_idx) || itemWaktu(_idx)) {
      _mode = MN_EDIT; _len = 0; _buf[0] = 0; _pesan[0] = 0;
    }
    else if (_idx == IT_MODE) {                 // ganti mode langsung, tanpa layar edit
      _p->mode = (_p->mode + 1) % 3;
      Penyimpanan::simpan(*_p);
      char m[21];
      snprintf(m, sizeof m, "Mode: %s", NAMA_MODE[_p->mode]);
      setPesan(m, now);
      return true;
    }
    else if (_idx == IT_RESET) {
      *_p = _def;
      Penyimpanan::simpan(*_p);
      setPesan("Default dipulihkan", now);
      return true;
    }
    else keMonitor();                           // Keluar
  }
  return false;
}

bool Menu::tombolEdit(char k, unsigned long now) {
  bool waktu = itemWaktu(_idx);
  if (k >= '0' && k <= '9') tambahDigit(k, waktu ? 4 : 3);
  else if (k == '*') hapusDigit();
  else if (k == 'D') { _mode = MN_DAFTAR; setPesan("Dibatalkan", now); }
  else if (k == 'C' && (_idx == IT_J1 || _idx == IT_J2)) {   // matikan jadwal
    _p->aktif[_idx - IT_J1] = 0;
    Penyimpanan::simpan(*_p);
    _mode = MN_DAFTAR;
    setPesan("Jadwal dimatikan", now);
    return true;
  }
  else if (k == '#') {
    if (_len == 0) { setPesan("Isi angka dulu", now); return false; }
    int v = atoi(_buf);

    if (waktu) {
      if (_len != 4) { setPesan("Format: 4 digit HHMM", now); return false; }
      uint8_t jam = v / 100, mnt = v % 100;
      if (jam > 23 || mnt > 59) { setPesan("Jam/menit tak sah", now); return false; }
      if (_idx == IT_JAM) {                     // diteruskan ke RTC oleh main
        _jamBaru = true; _jamH = jam; _jamM = mnt;
      } else {
        uint8_t s = _idx - IT_J1;
        _p->jam[s] = jam; _p->menit[s] = mnt; _p->aktif[s] = 1;
        Penyimpanan::simpan(*_p);
      }
      _mode = MN_DAFTAR;
      setPesan("Tersimpan!", now);
      return true;
    }

    if (!cekNilai(_idx, v, now)) return false;
    simpanNilai(_idx, v);
    _mode = MN_DAFTAR;
    setPesan("Tersimpan!", now);
    return true;
  }
  return false;
}

void Menu::update(unsigned long now) {
  if (_mode == MN_KUNCI) {
    if (now - _tKunci >= 5000) keMonitor();
  } else if (_mode != MN_MONITOR && now - _tAktif >= 30000) {
    keMonitor();
  }
}

void Menu::tampilkan(Tampilan &t, unsigned long now) {
  char b[24], v[10];
  bool adaPesan = _pesan[0] && (now - _tPesan < 2000);

  switch (_mode) {
    case MN_LOGIN:
      t.tulis(0, "LOGIN PENGATURAN");
      strcpy(b, "PIN: ");
      for (uint8_t i = 0; i < _len; i++) b[5 + i] = '*';
      b[5 + _len] = 0;
      t.tulis(1, b);
      t.tulis(2, "");
      t.tulis(3, adaPesan ? _pesan : "#=OK *=hapus D=batal");
      break;

    case MN_DAFTAR: {
      t.tulis(0, adaPesan ? _pesan : "== PENGATURAN ==");
      uint8_t awal = (_idx < 1) ? 0 : _idx - 1;
      if (awal > JML_ITEM - 3) awal = JML_ITEM - 3;
      for (uint8_t r = 0; r < 3; r++) {
        uint8_t i = awal + r;
        nilaiItem(i, v, sizeof v);
        snprintf(b, sizeof b, "%c%-13s%6s", (i == _idx) ? '>' : ' ', NAMA[i], v);
        t.tulis(r + 1, b);
      }
      break;
    }

    case MN_EDIT: {
      bool waktu = itemWaktu(_idx);
      snprintf(b, sizeof b, "EDIT: %s", NAMA[_idx]);
      t.tulis(0, b);
      if (_idx == IT_JAM) {
        t.tulis(1, "Jam sekarang (HHMM)");
      } else {
        nilaiItem(_idx, v, sizeof v);
        snprintf(b, sizeof b, "Lama: %s", v);
        t.tulis(1, b);
      }
      snprintf(b, sizeof b, "Baru%s: %s_", waktu ? "(HHMM)" : "", _buf);
      t.tulis(2, b);
      const char *petunjuk = (_idx == IT_J1 || _idx == IT_J2) ? "#=ok C=OFF D=batal"
                                                              : "#=simpan *=hps D=bth";
      t.tulis(3, adaPesan ? _pesan : petunjuk);
      break;
    }

    case MN_KUNCI: {
      int sisa = 5 - (int)((now - _tKunci) / 1000);
      if (sisa < 1) sisa = 1;
      t.tulis(0, "SALAH 3x: TERKUNCI");
      snprintf(b, sizeof b, "Coba lagi: %d detik", sisa);
      t.tulis(1, b);
      t.tulis(2, "");
      t.tulis(3, "");
      break;
    }

    default: break;
  }
}