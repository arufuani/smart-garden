#include "Aktuator.h"

#define BIT_RELAY  (1 << PL0)
#define BIT_HIJAU  (1 << PL1)
#define BIT_KUNING (1 << PL2)
#define BIT_MERAH  (1 << PL3)
#define MASK_L     (BIT_RELAY | BIT_HIJAU | BIT_KUNING | BIT_MERAH)

void Aktuator::begin(uint8_t pinBuzzer, bool relayAktifHigh) {
  _pinBuz = pinBuzzer;
  _aktifHigh = relayAktifHigh;
  pinMode(_pinBuz, OUTPUT);
  DDRL |= MASK_L;                  // PL0-PL3 sebagai output
  set(false, false, false, false); // semua mati, relay dipastikan OFF
}

void Aktuator::set(bool pompa, bool hijau, bool kuning, bool merah) {
  _pompa = pompa;
  uint8_t v = 0;
  bool relayBit = _aktifHigh ? pompa : !pompa;   // active LOW dibalik
  if (relayBit) v |= BIT_RELAY;
  if (hijau)    v |= BIT_HIJAU;
  if (kuning)   v |= BIT_KUNING;
  if (merah)    v |= BIT_MERAH;
  PORTL = (PORTL & ~MASK_L) | v;                 // ubah 4 pin sekaligus
}

void Aktuator::alarm(bool aktif) {
  if (!aktif) { noTone(_pinBuz); return; }
  if (millis() - _tBeep >= 1000) {
    _tBeep = millis();
    tone(_pinBuz, 1000, 150);
  }
}