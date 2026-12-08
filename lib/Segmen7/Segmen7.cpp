#include "Segmen7.h"

Segmen7 segmen7;

// Common cathode, urutan bit: dp g f e d c b a
static const uint8_t TABEL[10] = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111, 0b01100110,
  0b01101101, 0b01111101, 0b00000111, 0b01111111, 0b01101111
};

uint8_t Segmen7::polaKarakter(char c) const {
  if (c >= '0' && c <= '9') return TABEL[c - '0'];
  switch (c) {
    case '-': return 0b01000000;
    case 'E': return 0b01111001;
    case 'r': return 0b01010000;
    default:  return 0;
  }
}

void Segmen7::begin(uint8_t dataPin, uint8_t latchPin, uint8_t clockPin) {
  pinMode(dataPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);

  // Alamat register port dan mask bit dicari sekali di sini,
  // supaya ISR bisa menulis pin langsung tanpa digitalWrite (jauh lebih cepat)
  _rData  = portOutputRegister(digitalPinToPort(dataPin));
  _mData  = digitalPinToBitMask(dataPin);
  _rLatch = portOutputRegister(digitalPinToPort(latchPin));
  _mLatch = digitalPinToBitMask(latchPin);
  _rClock = portOutputRegister(digitalPinToPort(clockPin));
  _mClock = digitalPinToBitMask(clockPin);

  // Timer1 mode CTC, prescaler 64: 16 MHz / 64 = 250 kHz, OCR1A = 249 -> 1 kHz (1 ms)
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
  OCR1A  = 249;
  TCNT1  = 0;
  TIMSK1 = (1 << OCIE1A);
  interrupts();
}

void Segmen7::angka(int nilai) {
  if (nilai < 0) nilai = 0;
  if (nilai > 9999) nilai = 9999;
  uint8_t p[4];
  p[0] = (nilai >= 1000) ? TABEL[(nilai / 1000) % 10] : 0;   // nol di depan dipadamkan
  p[1] = (nilai >= 100)  ? TABEL[(nilai / 100) % 10]  : 0;
  p[2] = (nilai >= 10)   ? TABEL[(nilai / 10) % 10]   : 0;
  p[3] = TABEL[nilai % 10];
  noInterrupts();
  for (uint8_t i = 0; i < 4; i++) _pola[i] = p[i];
  interrupts();
}

void Segmen7::teks(const char *t) {
  uint8_t p[4];
  bool habis = false;
  for (uint8_t i = 0; i < 4; i++) {
    char c = ' ';
    if (!habis) {
      if (t[i]) c = t[i];
      else habis = true;
    }
    p[i] = polaKarakter(c);
  }
  noInterrupts();
  for (uint8_t i = 0; i < 4; i++) _pola[i] = p[i];
  interrupts();
}

// Mengirim 8 bit, bit tertinggi dulu (sama seperti shiftOut MSBFIRST)
void Segmen7::kirimByte(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    if (b & 0x80) *_rData |= _mData; else *_rData &= ~_mData;
    *_rClock |= _mClock;
    *_rClock &= ~_mClock;
    b <<= 1;
  }
}

// Dipanggil tiap 1 ms: tampilkan SATU digit, bergantian (multiplexing)
void Segmen7::refresh() {
  uint8_t d = _digit;
  *_rLatch &= ~_mLatch;
  kirimByte((uint8_t)~(1 << d));     // byte pertama berakhir di IC digit (ujung rantai)
  kirimByte(_pola[d]);               // byte kedua berakhir di IC segmen
  *_rLatch |= _mLatch;
  _digit = (d + 1) & 3;
}

ISR(TIMER1_COMPA_vect) {
  segmen7.refresh();
}