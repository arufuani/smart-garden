#pragma once
#include <Arduino.h>


const uint8_t LCD_ADDR = 0x27;

// Kalibrasi sensor tanah (potensio: 0 = kering, 1023 = basah)
const int SOIL_ADC_KERING = 1023;
const int SOIL_ADC_BASAH  = 0;

// Tandon
const int TANDON_CM_KOSONG = 100;
const int TANDON_CM_PENUH  = 10;

// Kontrol (nilai awal, nanti bisa diubah lewat menu di cicilan 4)
const int SETPOINT_AWAL   = 50;      // %
const int HISTERISIS_AWAL = 20;      // % (band 40..60)
const unsigned long DURASI_SIRAM_MAKS = 30000UL;   // ms (demo 30 s, real 60 s+)
const unsigned long DURASI_COOLDOWN   = 10000UL;   // ms
const int TANDON_MIN_PERSEN  = 10;   // di bawah ini = ERROR
const int TANDON_PULIH_EXTRA = 10;   // pulih jika >= min + extra

// Relay: true jika modul aktif saat HIGH (Wokwi), false jika active LOW
const bool RELAY_AKTIF_HIGH = true;

const char PASSWORD_MENU[] = "1234";
const uint8_t MODE_AWAL     = 0;    // 0 = AUTO, 1 = JADWAL, 2 = MANUAL
const uint8_t JADWAL1_JAM   = 6;
const uint8_t JADWAL1_MENIT = 0;
const uint8_t JADWAL2_JAM   = 17;
const uint8_t JADWAL2_MENIT = 0;

// Flow sensor YF-S201: 7,5 Hz per L/menit -> 450 pulsa per liter
const uint16_t PULSA_PER_LITER = 450;
const bool CEK_ALIRAN = true;                      // false jika chip flow belum dipasang
const unsigned long ALIRAN_GRACE_MS   = 3000UL;    // beri waktu pompa mulai mengalir
const unsigned long ALIRAN_JENDELA_MS = 2000UL;    // tanpa pulsa selama ini = macet