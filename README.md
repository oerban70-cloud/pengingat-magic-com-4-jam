# Pengingat Magic Com 4 Jam — ESP32 + OLED + 4 LED + Buzzer

Nasi yang kelupaan berjam-jam di mode penghangat (warm) magic
com cepat basi. Alat ini pengingat waktu: sesudah nasi matang
dan magic com masuk mode warm, tekan tombol MULAI. ESP32
menghitung mundur 4 jam, OLED menampilkan sisa waktu, dan
4 LED menyala satu per jam berlalu. Saat waktu habis, buzzer
berbunyi berpola dan LED berkedip sampai tombol SELESAI
ditekan — saatnya memindahkan nasi ke wadah/kulkas atau
mengecek suhu penghangat.

Jujur: alat ini **tidak mengukur suhu** dan **tidak mendeteksi
basi**. Ia hanya pengingat waktu. Penghangat yang lemah (suhu
di bawah sekitar 60 derajat Celsius) bisa membuat nasi basi
**sebelum** 4 jam — cek suhu penghangat dulu. Buzzer hanya
terdengar bila kamu di rumah. Nasi yang sudah asam atau
berlendir dibuang, jangan dipanaskan ulang untuk
"menyelamatkannya".

Video YouTube (Short): https://youtube.com/shorts/lRGSVsvJQA8
Channel: Sagalana — https://www.youtube.com/@sagalana8347

## Skema

![Skema pengingat magic com 4 jam](schematic.png)

## Tabel wiring

| Komponen | Pin komponen | Pin ESP32 / tujuan |
|---|---|---|
| OLED SSD1306 (I2C 0x3C) | VCC | 3V3 |
| OLED SSD1306 | GND | GND |
| OLED SSD1306 | SDA | GPIO21 |
| OLED SSD1306 | SCL | GPIO22 |
| LED jam 1 | anoda | resistor 220 ohm ke GPIO25 |
| LED jam 2 | anoda | resistor 220 ohm ke GPIO26 |
| LED jam 3 | anoda | resistor 220 ohm ke GPIO27 |
| LED jam 4 | anoda | resistor 220 ohm ke GPIO14 |
| LED jam 1–4 | katoda | GND |
| Tombol MULAI | satu kaki | GPIO32, kaki lain GND (pull-up internal) |
| Tombol SELESAI/RESET | satu kaki | GPIO33, kaki lain GND (pull-up internal) |
| Buzzer aktif 5V | + | 5V (VIN) |
| Buzzer aktif 5V | − | kolektor 2N2222 |
| 2N2222 | emitor | GND |
| 2N2222 | basis | resistor 1k ke GPIO13 |
| Catu USB 5V | 5V / GND | VIN / GND ESP32 DevKit |

## Cara kerja

1. Letakkan alat di samping magic com, colok USB 5V. OLED
   menampilkan "4 JAM" dan perintah tekan MULAI.
2. Nasi matang / magic com masuk mode warm: tekan MULAI.
3. OLED menghitung mundur jam:menit:detik; LED jam menyala
   satu sesudah tiap jam berlalu.
4. Waktu habis: buzzer berbunyi berpola (bunyi–diam) dan
   keempat LED berkedip. Pindahkan nasi, lalu tekan SELESAI
   untuk mematikan bunyi. Tombol SELESAI juga membatalkan
   hitung mundur kapan saja.

Hitung mundur memakai `millis()` non-blocking dengan debounce
tombol, jadi tombol tetap responsif selama alat berjalan.
Daya USB dicabut berarti hitung mundur berhenti (tidak ada
baterai cadangan).

## Konfigurasi

Di bagian atas sketch `PengingatMagicCom4Jam.ino`:

- `DURASI_JAM` — lama pengingat, bawaan 4 jam.
- `POLA_BUZZER_MS` / `BUNYI_MS` — pola bunyi alarm.
- `PIN_LED_JAM`, `PIN_TOMBOL_MULAI`, `PIN_TOMBOL_SELESAI`,
  `PIN_BUZZER`, `PIN_OLED_SDA/SCL` — pin sesuai tabel wiring.

## Library

ZIP di folder `libraries/` (Adafruit SSD1306, Adafruit GFX,
Adafruit BusIO) — pasang lewat Arduino IDE: Sketch → Include
Library → Add .ZIP Library, atau ekstrak ke folder
`~/Arduino/libraries`.

## Compile terverifikasi

arduino-cli 1.6.0, board ESP32 Dev Module
(`esp32:esp32:esp32`, core ESP32 4.0.0): sketch 328.645 byte
(25% dari 1.310.720), variabel global 24.824 byte (7% dari
327.680). Belum tes fisik — angka arus LED/buzzer adalah
contoh hitungan, bukan ukur fisik.

## Lisensi

MIT — lihat `LICENSE`.
