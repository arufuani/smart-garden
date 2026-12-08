#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>

class Sensor {
public:
  void begin(uint8_t pinSoil, uint8_t pinTrig, uint8_t pinEcho);
  void setKalibrasiTanah(int adcKering, int adcBasah);
  void setTandon(int cmKosong, int cmPenuh);
  void update();                     // panggil terus di loop()

  int  tanahAdcMentah() const { return _soilMentah; }
  int  tanahAdc() const       { return _soilSum / N_SOIL; }
  int  tanahPersen() const;
  int  tandonCm() const       { return _jarakCm; }
  int  tandonPersen() const;
  bool tandonError() const    { return _gagal >= 3; }

private:
  static const uint8_t N_SOIL  = 10;   // moving average 10 sampel
  static const uint8_t N_JARAK = 5;    // median 5 data

  uint8_t _pinSoil = A0, _pinTrig = 0, _pinEcho = 0;
  int _adcKering = 0, _adcBasah = 1023;
  int _cmKosong = 100, _cmPenuh = 10;

  int     _soilBuf[N_SOIL];
  uint8_t _soilIdx = 0;
  long    _soilSum = 0;
  int     _soilMentah = 0;

  int     _jarakBuf[N_JARAK];
  uint8_t _jarakIdx = 0;
  int     _jarakCm = 0;
  uint8_t _gagal = 0;

  unsigned long _tSoil = 0, _tJarak = 0;

  int bacaJarakSekali();
  static int median5(const int *data);
};

#endif