#include "Sensor.h"

void Sensor::begin(uint8_t pinSoil, uint8_t pinTrig, uint8_t pinEcho) {
  _pinSoil = pinSoil;
  _pinTrig = pinTrig;
  _pinEcho = pinEcho;

  pinMode(_pinTrig, OUTPUT);
  pinMode(_pinEcho, INPUT);
  digitalWrite(_pinTrig, LOW);

  // Isi buffer dengan pembacaan awal supaya rata-rata langsung valid
  int awal = analogRead(_pinSoil);
  _soilSum = 0;
  for (uint8_t i = 0; i < N_SOIL; i++) {
    _soilBuf[i] = awal;
    _soilSum += awal;
  }
  _soilMentah = awal;

  int j = bacaJarakSekali();
  if (j < 0) j = _cmKosong;
  for (uint8_t i = 0; i < N_JARAK; i++) _jarakBuf[i] = j;
  _jarakCm = j;
}

void Sensor::setKalibrasiTanah(int adcKering, int adcBasah) {
  _adcKering = adcKering;
  _adcBasah  = adcBasah;
}

void Sensor::setTandon(int cmKosong, int cmPenuh) {
  _cmKosong = cmKosong;
  _cmPenuh  = cmPenuh;
}

void Sensor::update() {
  unsigned long now = millis();

  // Tanah: 1 sampel tiap 50 ms, moving average 10 sampel (jendela 0,5 detik)
  if (now - _tSoil >= 50) {
    _tSoil = now;
    _soilMentah = analogRead(_pinSoil);
    _soilSum -= _soilBuf[_soilIdx];      // buang sampel paling lama
    _soilBuf[_soilIdx] = _soilMentah;
    _soilSum += _soilMentah;             // tambah sampel terbaru
    _soilIdx = (_soilIdx + 1) % N_SOIL;
  }

  // Tandon: 1 pengukuran tiap 100 ms, ambil median 5 data terakhir
  if (now - _tJarak >= 100) {
    _tJarak = now;
    int j = bacaJarakSekali();
    if (j < 0) {
      if (_gagal < 255) _gagal++;        // sensor tidak membalas
    } else {
      _gagal = 0;
      _jarakBuf[_jarakIdx] = j;
      _jarakIdx = (_jarakIdx + 1) % N_JARAK;
      _jarakCm = median5(_jarakBuf);
    }
  }
}

int Sensor::bacaJarakSekali() {
  digitalWrite(_pinTrig, LOW);  delayMicroseconds(2);
  digitalWrite(_pinTrig, HIGH); delayMicroseconds(10);
  digitalWrite(_pinTrig, LOW);
  unsigned long durasi = pulseIn(_pinEcho, HIGH, 25000UL);   // batas sekitar 4 m
  if (durasi == 0) return -1;                                // timeout
  return (int)(durasi * 0.034 / 2);
}

int Sensor::tanahPersen() const {
  long p = map(tanahAdc(), _adcKering, _adcBasah, 0, 100);
  return (int)constrain(p, 0, 100);
}

int Sensor::tandonPersen() const {
  long p = map(_jarakCm, _cmKosong, _cmPenuh, 0, 100);
  return (int)constrain(p, 0, 100);
}

int Sensor::median5(const int *data) {
  int t[5];
  for (uint8_t i = 0; i < 5; i++) t[i] = data[i];
  // insertion sort, lalu ambil nilai tengah
  for (uint8_t i = 1; i < 5; i++) {
    int kunci = t[i];
    int8_t j = i - 1;
    while (j >= 0 && t[j] > kunci) {
      t[j + 1] = t[j];
      j--;
    }
    t[j + 1] = kunci;
  }
  return t[2];
}