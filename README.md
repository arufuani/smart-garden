# Smart Garden House

Sistem penyiraman tanaman otomatis berbasis **Arduino Mega 2560 (ATmega2560)**, dibuat sebagai tugas besar mata kuliah Sistem Mikrokontroler. Seluruh pengerjaan berupa **simulasi di Wokwi** (VS Code + PlatformIO), tanpa perangkat keras fisik.

## Fitur
- Kontrol otomatis kelembapan tanah dengan histerisis (setpoint 50%, histerisis 20%, ON di 40%, OFF di 60%)
- Tiga mode: AUTO, JADWAL (RTC, 2 slot harian), MANUAL
- State machine: IDLE, SIRAM, COOLDOWN, ERROR
- Proteksi: tandon kosong, sensor tandon rusak, tombol darurat (interupsi), pompa macet (cek aliran)
- Menu pengaturan berpassword dengan penyimpanan EEPROM (magic byte + checksum)
- Pengukuran tandon dengan HC-SR04 (median 5 sampel), bar 8 LED lewat 74HC595
- Flow meter dengan interupsi eksternal (liter per menit dan total volume)
- 7-segment 4 digit dengan multiplexing di ISR Timer1 (persen tanah, sisa detik, "Err")
- Dua custom chip buatan sendiri (Wokwi Chips API): sensor tanah dan flow meter
- Pencatatan CSV lewat Serial (9600 baud)

## Perangkat (simulasi Wokwi)
Arduino Mega 2560, LCD I2C 20x4, RTC DS1307, keypad 4x4, sensor kelembapan tanah (custom chip), HC-SR04, flow meter (custom chip), relay, tombol darurat, LED hijau/kuning/merah, buzzer, 2x 74HC595 untuk bar LED dan 7-segment.

## Pin utama
| Fungsi | Pin Mega |
|---|---|
| LCD I2C (0x27) dan RTC DS1307 (0x68) | SDA 20, SCL 21 |
| Keypad baris | 22, 23, 24, 25 |
| Keypad kolom | 26, 27, 28, 29 |
| Sensor tanah (AO) | A0 |
| HC-SR04 TRIG / ECHO | 39 / 40 |
| Tombol darurat (INT4) | 2 |
| Flow meter OUT (INT5) | 3 |
| Relay | 49 |
| LED hijau / kuning / merah | 48 / 47 / 46 |
| Buzzer | 9 |
| Bar LED 595: DS / STCP / SHCP | 30 / 31 / 32 |
| 7-segment 595: DS / STCP / SHCP | 33 / 34 / 35 |

## Struktur
```
include/   pins.h, config.h
lib/       Sensor, Tampilan, Aktuator, Kontrol, Pengaturan,
           Menu, Jadwal, BarLed, FlowMeter, Segmen7
src/       main.cpp
chips/     custom chip (.chip.json dan .chip.wasm)
diagram.json, wokwi.toml, platformio.ini
```

## Cara menjalankan
1. Pasang VS Code dengan ekstensi PlatformIO dan Wokwi for VS Code (butuh lisensi gratis dari Wokwi).
2. Buka folder proyek, lalu build: `PlatformIO: Build`.
3. Setelah SUCCESS, tekan `F1`, pilih `Wokwi: Start Simulator`.
4. Uji dengan menggeser slider sensor tanah dan HC-SR04 di simulator.

## Kontrol
| Tombol | Fungsi |
|---|---|
| `*` | masuk menu (password awal 1234) |
| `A` / `B` | mulai / berhenti (mode MANUAL) |
| `#` | konfirmasi untuk keluar dari ERROR |

## Kemajuan
- [x] Tahap 1-7: rangkaian, sensor, kontrol, menu, EEPROM, jadwal RTC, flow meter dan custom chip
- [x] Tahap 8a: 7-segment 4 digit dengan Timer1
- [ ] Rencana: DHT22, PIR, servo, MAX7219 (opsional)

## Pernyataan penggunaan AI
Kode dan dokumentasi proyek ini dibuat dengan bantuan asisten AI (Claude). Rangkaian dirakit, dijalankan, dan diuji sendiri di simulator oleh penulis, dan hasil pengujian dicatat per tahap.

## Penulis
- Rofi Alfani Aziz
- Bryan