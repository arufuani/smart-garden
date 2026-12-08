#ifndef AKTUATOR_H
#define AKTUATOR_H

#include <Arduino.h>

// Pemetaan PORTL (Mega): PL0 = relay (49), PL1 = hijau (48),
// PL2 = kuning (47), PL3 = merah (46)
class Aktuator {
public:
  void begin(uint8_t pinBuzzer, bool relayAktifHigh);
  void set(bool pompa, bool hijau, bool kuning, bool merah);
  void alarm(bool aktif);          // beep tiap 1 detik, non-blocking
  bool pompaMenyala() const { return _pompa; }

private:
  uint8_t _pinBuz = 0;
  bool _aktifHigh = true;
  bool _pompa = false;
  unsigned long _tBeep = 0;
};

#endif