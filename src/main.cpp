#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Keypad.h>
#include "pins.h"
#include "config.h"
#include <Sensor.h>
#include <Tampilan.h>
#include <Aktuator.h>
#include <Kontrol.h>
#include <Pengaturan.h>
#include <Menu.h>
#include <Jadwal.h>
#include <BarLed.h>
#include <FlowMeter.h>
#include <Segmen7.h>

RTC_DS1307 rtc;
Sensor     sensor;
Tampilan   layar(LCD_ADDR);
Aktuator   aktuator;
Kontrol    kontrol;
Menu       menu;
Jadwal     jadwal;
BarLed     bar;
FlowMeter  flow;
Pengaturan pengaturan, bawaan;

const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'}, {'4','5','6','B'}, {'7','8','9','C'}, {'*','0','#','D'}
};
byte rowPins[ROWS] = {22, 23, 24, 25};
byte colPins[COLS] = {26, 27, 28, 29};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

volatile bool daruratLatch = false;
volatile unsigned long tDarurat = 0;

void daruratISR() {
  unsigned long now = millis();
  if (now - tDarurat > 50) { tDarurat = now; daruratLatch = true; }
}

DateTime sekarang;
bool     jadwalPulse = false;
uint8_t  lewatTerakhir = 0;
bool     lewatTampil = false;
unsigned long tLewat = 0, tRtc = 0, tLcd = 0, tLog = 0;

const char *teksError(PenyebabError e) {
  switch (e) {
    case ERR_TANDON:  return "TANDON KOSONG  #=OK";
    case ERR_SENSOR:  return "SENSOR TANDON RUSAK";
    case ERR_DARURAT: return "DARURAT! lepas, #=OK";
    case ERR_ALIRAN:  return "POMPA MACET   #=OK";
    default:          return "";
  }
}

const char *namaLcd(StateSiram s) {
  switch (s) {
    case ST_IDLE:     return "IDLE";
    case ST_SIRAM:    return "SIRAM";
    case ST_COOLDOWN: return "COOL";
    default:          return "ERROR";
  }
}

void fmtJadwal(uint8_t i, char *out) {
  if (jadwal.aktif(i)) sprintf(out, "%02d:%02d", jadwal.jam(i), jadwal.menit(i));
  else                 strcpy(out, "--:--");
}

void infoMode(char *buf, size_t n) {
  switch (kontrol.mode()) {
    case MODE_AUTO:
      snprintf(buf, n, "Mode AUTO  SP%d H%d", kontrol.setpoint(), kontrol.histerisis());
      break;
    case MODE_JADWAL: {
      char a[6], b[6];
      fmtJadwal(0, a); fmtJadwal(1, b);
      snprintf(buf, n, "JADWAL %s %s", a, b);
      break;
    }
    default:
      snprintf(buf, n, "MANUAL A:ON B:OFF");
  }
}

void terapkan() {
  kontrol.setSetpoint(pengaturan.sp);
  kontrol.setHisterisis(pengaturan.h);
  kontrol.setDurasiSiramMaks(pengaturan.durSiram * 1000UL);
  kontrol.setCooldown(pengaturan.cooldown * 1000UL);
  kontrol.setMode((ModeKontrol)pengaturan.mode);
  for (uint8_t i = 0; i < 2; i++)
    jadwal.set(i, pengaturan.jam[i], pengaturan.menit[i], pengaturan.aktif[i]);

  Serial.print("# SET sp=");   Serial.print(pengaturan.sp);
  Serial.print(" h=");         Serial.print(pengaturan.h);
  Serial.print(" siram=");     Serial.print(pengaturan.durSiram);
  Serial.print("s cooldown="); Serial.print(pengaturan.cooldown);
  Serial.print("s mode=");     Serial.println(Kontrol::namaMode((ModeKontrol)pengaturan.mode));
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  layar.begin();
  layar.tulis(1, "  SMART GARDEN HOUSE");
  layar.tulis(2, "  Memulai sistem...");

  if (!rtc.begin()) Serial.println("RTC tidak ditemukan!");
  if (!rtc.isrunning()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  sekarang = rtc.now();

  sensor.begin(PIN_SOIL, PIN_TRIG, PIN_ECHO);
  sensor.setKalibrasiTanah(SOIL_ADC_KERING, SOIL_ADC_BASAH);
  sensor.setTandon(TANDON_CM_KOSONG, TANDON_CM_PENUH);

  aktuator.begin(PIN_BUZ, RELAY_AKTIF_HIGH);
  bar.begin(PIN_595_DS, PIN_595_LATCH, PIN_595_CLK);
  flow.begin(PIN_FLOW, PULSA_PER_LITER);
  segmen7.begin(PIN_7S_DS, PIN_7S_LATCH, PIN_7S_CLK);

  kontrol.setTandon(TANDON_MIN_PERSEN, TANDON_PULIH_EXTRA);
  kontrol.setCekAliran(CEK_ALIRAN, ALIRAN_GRACE_MS);

  bawaan.sp       = SETPOINT_AWAL;
  bawaan.h        = HISTERISIS_AWAL;
  bawaan.durSiram = (uint16_t)(DURASI_SIRAM_MAKS / 1000UL);
  bawaan.cooldown = (uint16_t)(DURASI_COOLDOWN / 1000UL);
  bawaan.mode     = MODE_AWAL;
  bawaan.jam[0]   = JADWAL1_JAM;  bawaan.menit[0] = JADWAL1_MENIT;  bawaan.aktif[0] = 1;
  bawaan.jam[1]   = JADWAL2_JAM;  bawaan.menit[1] = JADWAL2_MENIT;  bawaan.aktif[1] = 1;

  bool dariEeprom = Penyimpanan::muat(pengaturan);
  if (!dariEeprom) pengaturan = bawaan;
  Serial.println(dariEeprom ? "# Pengaturan dimuat dari EEPROM"
                            : "# EEPROM kosong, pakai nilai bawaan");
  terapkan();
  menu.begin(&pengaturan, bawaan, PASSWORD_MENU);

  pinMode(PIN_STOP, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_STOP), daruratISR, FALLING);

  layar.tulis(2, dariEeprom ? "  Setelan: EEPROM" : "  Setelan: bawaan");
  layar.tulis(3, "  Tekan * = menu");
  delay(1500);
  layar.bersihkan();

  Serial.println("t_ms,tanah_persen,tandon_persen,state,pompa,mode,flow_hz,flow_lpm_x10,total_cl");
}

void loop() {
  sensor.update();
  flow.update(millis());

  char k = keypad.getKey();
  StateSiram sebelum = kontrol.state();
  bool menuAktif = menu.aktif();

  if (k == '#' && !menuAktif) {
    if (digitalRead(PIN_STOP) == HIGH) daruratLatch = false;
    kontrol.konfirmasi();
  }
  if (k && !menuAktif && sebelum != ST_ERROR) {
    if (k == 'A') kontrol.perintahMulai();
    if (k == 'B') kontrol.perintahBerhenti();
  }
  if (k && sebelum != ST_ERROR) {
    if (menu.tangani(k, millis())) terapkan();
  }
  if (k) tLcd = 0;
  menu.update(millis());

  uint8_t jh, jm;
  if (menu.ambilJamBaru(jh, jm)) {
    DateTime n = rtc.now();
    rtc.adjust(DateTime(n.year(), n.month(), n.day(), jh, jm, 0));
    sekarang = rtc.now();
    Serial.println("# JAM diatur dari menu");
  }

  if (millis() - tRtc >= 500) {
    tRtc = millis();
    sekarang = rtc.now();
    if (jadwal.cek(sekarang.hour(), sekarang.minute(), sekarang.day())) {
      jadwalPulse = true;
      Serial.println("# JADWAL tiba");
    }
  }

  noInterrupts();
  bool darurat = daruratLatch;
  interrupts();

  Masukan m;
  m.tanahPersen  = sensor.tanahPersen();
  m.tandonPersen = sensor.tandonPersen();
  m.tandonError  = sensor.tandonError();
  m.darurat      = darurat;
  m.jadwalTiba   = jadwalPulse;
  m.aliranAda    = flow.ada(millis(), ALIRAN_JENDELA_MS);
  jadwalPulse = false;
  kontrol.update(m, millis());

  StateSiram s = kontrol.state();
  if (s == ST_ERROR && menu.aktif()) menu.paksaKeluar();

  if (kontrol.jumlahLewat() != lewatTerakhir) {
    lewatTerakhir = kontrol.jumlahLewat();
    lewatTampil = true;
    tLewat = millis();
    Serial.println("# JADWAL dilewati: tanah sudah basah");
  }
  if (lewatTampil && millis() - tLewat >= 4000) lewatTampil = false;

  aktuator.set(s == ST_SIRAM,
               s == ST_IDLE || s == ST_COOLDOWN,
               s == ST_SIRAM || s == ST_COOLDOWN,
               s == ST_ERROR);
  aktuator.alarm(s == ST_ERROR);

  if (sensor.tandonError()) bar.kedip(millis());
  else                      bar.tampil(sensor.tandonPersen());

  // 7-segment: ERROR = "Err", SIRAM/COOLDOWN = sisa detik, selain itu = persen tanah
  if (s == ST_ERROR)                          segmen7.teks("Err ");
  else if (s == ST_SIRAM || s == ST_COOLDOWN) segmen7.angka(kontrol.sisaDetik(millis()));
  else                                        segmen7.angka(sensor.tanahPersen());

  bool dalamMenu = menu.aktif();
  if (millis() - tLcd >= (dalamMenu ? 200UL : 500UL)) {
    tLcd = millis();
    if (dalamMenu) {
      menu.tampilkan(layar, millis());
    } else {
      char buf[21], st[14];

      if (s == ST_SIRAM || s == ST_COOLDOWN)
        snprintf(st, sizeof(st), "%s %d", namaLcd(s), kontrol.sisaDetik(millis()));
      else
        snprintf(st, sizeof(st), "%s", namaLcd(s));
      snprintf(buf, sizeof(buf), "%02d:%02d:%02d %s",
               sekarang.hour(), sekarang.minute(), sekarang.second(), st);
      layar.tulis(0, buf);

      layar.barisBar(1, "Tanah", sensor.tanahPersen());
      if (sensor.tandonError()) layar.tulis(2, "Tandon: SENSOR ERROR");
      else                      layar.barisBar(2, "Tandon", sensor.tandonPersen());

      if (s == ST_ERROR) {
        layar.tulis(3, teksError(kontrol.penyebab()));
      } else if (lewatTampil) {
        layar.tulis(3, "Jadwal lewat: basah");
      } else if (s == ST_SIRAM) {
        if ((millis() / 2000UL) % 2 == 0) {
          snprintf(buf, sizeof(buf), "Pemicu: %s", kontrol.pemicu());
        } else {
          int l10 = flow.lpmX10();
          unsigned long cl = flow.totalCl();
          snprintf(buf, sizeof(buf), "%d.%d L/m  T:%lu.%02lu L",
                   l10 / 10, l10 % 10, cl / 100, cl % 100);
        }
        layar.tulis(3, buf);
      } else {
        infoMode(buf, sizeof(buf));
        layar.tulis(3, buf);
      }
    }
  }

  if (millis() - tLog >= 200) {
    tLog = millis();
    Serial.print(millis());                          Serial.print(',');
    Serial.print(sensor.tanahPersen());              Serial.print(',');
    Serial.print(sensor.tandonPersen());             Serial.print(',');
    Serial.print(Kontrol::namaState(s));             Serial.print(',');
    Serial.print(aktuator.pompaMenyala() ? 1 : 0);   Serial.print(',');
    Serial.print(Kontrol::namaMode(kontrol.mode())); Serial.print(',');
    Serial.print(flow.frekuensiHz());                Serial.print(',');
    Serial.print(flow.lpmX10());                     Serial.print(',');
    Serial.println(flow.totalCl());
  }
}