#ifndef FLOWMETER_H
#define FLOWMETER_H

#include <Arduino.h>

// Penghitung pulsa sensor aliran lewat interupsi eksternal (materi minggu 13)
class FlowMeter {
public:
  void begin(uint8_t pin, uint16_t pulsaPerLiter);
  void update(unsigned long now);                         // panggil terus di loop()

  bool ada(unsigned long now, unsigned long jendelaMs) const;  // ada pulsa baru-baru ini?
  unsigned long frekuensiHz() const { return _freq; }
  int  lpmX10() const;                                    // liter/menit x 10 (tanpa float)
  unsigned long totalCl() const;                          // total centiliter (1 cl = 0,01 L)
  unsigned long totalPulsa() const;
  void resetTotal();

private:
  static void isr();
  static volatile unsigned long _cnt;
  static volatile unsigned long _tAkhir;

  uint16_t _ppl = 450;
  unsigned long _freq = 0;
  unsigned long _cLalu = 0;
  unsigned long _tHitung = 0;
  unsigned long _basis = 0;      // pulsa saat total terakhir di-reset

  void salin(unsigned long &c, unsigned long &t) const;
};

#endif