#include "Kontrol.h"

PenyebabError Kontrol::cekGangguan(const Masukan &m) const {
  if (m.darurat)                    return ERR_DARURAT;
  if (m.tandonError)                return ERR_SENSOR;
  if (m.tandonPersen < _tandonMin)  return ERR_TANDON;
  return ERR_NONE;
}

void Kontrol::update(const Masukan &m, unsigned long now) {
  PenyebabError g = cekGangguan(m);

  // Pompa macet: sedang SIRAM, sudah lewat masa tunggu, tapi tidak ada aliran
  if (g == ERR_NONE && _state == ST_SIRAM && _cekAliran &&
      now - _tMulai >= _graceAliran && !m.aliranAda) {
    g = ERR_ALIRAN;
  }

  // Jadwal yang tiba ditampung dulu (latch), dipakai begitu state kembali IDLE
  if (m.jadwalTiba && _mode == MODE_JADWAL) _tertunda = true;

  // Gangguan menang atas state apa pun, di mode apa pun
  if (_state != ST_ERROR && g != ERR_NONE) {
    _penyebab = g;
    _alasan = "ERROR";
    _tertunda = false;
    _cmdMulai = _cmdStop = _konfirmasi = false;
    ke(ST_ERROR, now);
    return;
  }

  switch (_state) {
    case ST_IDLE:
      if (_mode == MODE_AUTO) {
        if (m.tanahPersen <= batasBawah()) mulaiSiram("KERING", now);
      } else if (_mode == MODE_JADWAL) {
        if (_tertunda) {
          _tertunda = false;
          if (m.tanahPersen < batasAtas()) {
            mulaiSiram("JADWAL", now);
          } else {
            _alasan = "LEWAT:BASAH";
            _lewat++;
          }
        }
      } else {
        if (_cmdMulai) mulaiSiram("MANUAL", now);
      }
      break;

    case ST_SIRAM:
      if (_cmdStop) {
        _alasan = "STOP";
        ke(ST_COOLDOWN, now);
      } else if (_mode != MODE_MANUAL && m.tanahPersen >= batasAtas()) {
        _alasan = "BASAH";
        ke(ST_COOLDOWN, now);
      } else if (now - _tMulai >= _durSiram) {
        _alasan = "TIMEOUT";
        ke(ST_COOLDOWN, now);
      }
      break;

    case ST_COOLDOWN:
      if (now - _tMulai >= _durCool) ke(ST_IDLE, now);
      break;

    case ST_ERROR: {
      // Penyebab ditahan: ERR_ALIRAN tidak hilang sendiri saat pompa sudah mati
      if (g != ERR_NONE) _penyebab = g;
      bool pulih = !m.darurat && !m.tandonError &&
                   m.tandonPersen >= _tandonMin + _tandonPulih;
      if (pulih && _konfirmasi) {
        _penyebab = ERR_NONE;
        _alasan = "-";
        ke(ST_IDLE, now);
      }
      break;
    }
  }
  _konfirmasi = false;
  _cmdMulai = false;
  _cmdStop = false;
}

int Kontrol::sisaDetik(unsigned long now) const {
  unsigned long batas = (_state == ST_SIRAM) ? _durSiram :
                        (_state == ST_COOLDOWN) ? _durCool : 0;
  if (batas == 0) return 0;
  unsigned long lewat = now - _tMulai;
  if (lewat >= batas) return 0;
  return (int)((batas - lewat + 999) / 1000);
}

const char *Kontrol::namaState(StateSiram s) {
  switch (s) {
    case ST_IDLE:     return "IDLE";
    case ST_SIRAM:    return "SIRAM";
    case ST_COOLDOWN: return "COOLDOWN";
    default:          return "ERROR";
  }
}

const char *Kontrol::namaMode(ModeKontrol m) {
  switch (m) {
    case MODE_AUTO:   return "AUTO";
    case MODE_JADWAL: return "JADWAL";
    default:          return "MANUAL";
  }
}