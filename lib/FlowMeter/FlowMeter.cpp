#include "FlowMeter.h"

volatile unsigned long FlowMeter::_cnt = 0;
volatile unsigned long FlowMeter::_tAkhir = 0;

// ISR singkat: hanya hitung dan catat waktu. TANPA debounce, karena sensor
// elektronik tidak memantul seperti tombol mekanis
void FlowMeter::isr() {
  _cnt++;
  _tAkhir = millis();
}

void FlowMeter::begin(uint8_t pin, uint16_t pulsaPerLiter) {
  _ppl = pulsaPerLiter;
  pinMode(pin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pin), isr, RISING);
}

// Variabel 4 byte dibaca dengan interupsi dimatikan sebentar (pola minggu 13)
void FlowMeter::salin(unsigned long &c, unsigned long &t) const {
  noInterrupts();
  c = _cnt;
  t = _tAkhir;
  interrupts();
}

void FlowMeter::update(unsigned long now) {
  unsigned long dt = now - _tHitung;
  if (dt < 1000) return;                       // hitung frekuensi tiap 1 detik
  unsigned long c, t;
  salin(c, t);
  unsigned long delta = c - _cLalu;
  _freq = (delta * 1000UL + dt / 2) / dt;      // pulsa per detik = Hz
  _cLalu = c;
  _tHitung = now;
}

bool FlowMeter::ada(unsigned long now, unsigned long jendelaMs) const {
  unsigned long c, t;
  salin(c, t);
  if (c == 0) return false;
  return (long)(now - t) <= (long)jendelaMs;   // bertanda: ISR boleh sedikit "di masa depan"
}

int FlowMeter::lpmX10() const {
  // L/menit = Hz x 60 / pulsa-per-liter ; dikali 10 supaya satu desimal tanpa float
  return (int)((_freq * 600UL + _ppl / 2) / _ppl);
}

unsigned long FlowMeter::totalPulsa() const {
  unsigned long c, t;
  salin(c, t);
  return c - _basis;
}

unsigned long FlowMeter::totalCl() const {
  return totalPulsa() * 100UL / _ppl;
}

void FlowMeter::resetTotal() {
  unsigned long c, t;
  salin(c, t);
  _basis = c;
}