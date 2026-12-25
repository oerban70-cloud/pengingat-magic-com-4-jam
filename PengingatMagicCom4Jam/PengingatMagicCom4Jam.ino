/*
 * Video YouTube (Short): (placeholder — link menyusul setelah tayang)
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */
/*
 * Pengingat Magic Com 4 Jam — ESP32 + OLED + 4 LED + buzzer
 *
 * Nasi yang kelupaan berjam-jam di mode penghangat (warm)
 * magic com cepat basi. Alat ini pengingat waktu: sesudah
 * nasi matang dan magic com masuk mode warm, tekan tombol
 * MULAI. ESP32 menghitung mundur 4 jam, OLED menampilkan
 * sisa waktu, 4 LED menyala satu per jam berlalu. Saat
 * waktu habis, buzzer berbunyi berpola dan LED berkedip
 * sampai tombol SELESAI ditekan — saatnya memindahkan nasi
 * ke wadah/kulkas atau mengecek suhu penghangat.
 *
 * JUJUR: alat ini TIDAK mengukur suhu dan TIDAK mendeteksi
 * basi. Ia hanya pengingat waktu. Penghangat yang lemah
 * (suhu di bawah sekitar 60 derajat Celsius) bisa membuat
 * nasi basi SEBELUM 4 jam — cek suhu penghangat dulu.
 * Buzzer hanya terdengar bila kamu di rumah. Nasi yang
 * sudah asam atau berlendir dibuang, jangan dipanaskan
 * ulang untuk "menyelamatkannya".
 *
 * Wiring:
 *   OLED SSD1306 I2C 0x3C 128x64: VCC 3V3, GND,
 *     SDA GPIO21, SCL GPIO22
 *   LED penanda jam 1..4: GPIO25, GPIO26, GPIO27, GPIO14,
 *     masing-masing lewat resistor seri 220 ohm ke anoda,
 *     katoda ke GND
 *   Tombol MULAI: GPIO32 ke GND (pull-up internal)
 *   Tombol SELESAI/RESET: GPIO33 ke GND (pull-up internal)
 *   Buzzer aktif 5V: buzzer+ ke 5V (VIN), buzzer- ke
 *     kolektor 2N2222, emitor 2N2222 ke GND,
 *     basis 2N2222 lewat resistor 1k ke GPIO13
 *   Catu: USB 5V ke ESP32 DevKit
 *
 * Cara pakai:
 *   1. Letakkan alat di samping magic com, colok USB 5V.
 *   2. Nasi matang / magic com masuk mode warm: tekan MULAI.
 *   3. OLED menghitung mundur, LED menyala tiap jam berlalu.
 *   4. Buzzer bunyi = 4 jam habis. Pindahkan nasi, lalu
 *      tekan SELESAI untuk mematikan bunyi.
 *   Tombol SELESAI juga membatalkan hitung mundur kapan saja.
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- Konfigurasi (ubah di sini) ----------------
const unsigned long DURASI_JAM = 4;          // lama pengingat (jam)
const unsigned long MS_PER_JAM = 3600000UL;  // milidetik per jam
const unsigned long MS_PER_MENIT = 60000UL;
const unsigned long MS_PER_DETIK = 1000UL;
const unsigned long DEBOUNCE_MS = 40;        // anti pantulan tombol
const unsigned long POLA_BUZZER_MS = 600;    // satu siklus bunyi/diam
const unsigned long BUNYI_MS = 350;          // lama bunyi per siklus
const unsigned long KEDIP_LED_MS = 300;      // kedip LED saat alarm
const unsigned long SEGAR_LAYAR_MS = 250;    // jeda gambar ulang OLED

const int PIN_OLED_SDA = 21;
const int PIN_OLED_SCL = 22;
const int ALAMAT_OLED = 0x3C;
const int LEBAR_OLED = 128;
const int TINGGI_OLED = 64;

const int PIN_LED_JAM[4] = {25, 26, 27, 14};  // LED jam ke-1..4
const int JUMLAH_LED = 4;
const int PIN_TOMBOL_MULAI = 32;
const int PIN_TOMBOL_SELESAI = 33;
const int PIN_BUZZER = 13;  // ke basis 2N2222 lewat resistor 1k

Adafruit_SSD1306 layar(LEBAR_OLED, TINGGI_OLED, &Wire, -1);

// ---------------- Keadaan alat ----------------
enum Keadaan { SIAGA, MENGHITUNG, ALARM };
Keadaan keadaan = SIAGA;
unsigned long mulaiPadaMs = 0;     // millis() saat MULAI ditekan
unsigned long gambarTerakhirMs = 0;

// Keadaan tombol untuk debounce (per tombol)
struct Tombol {
  int pin;
  bool terbacaTerakhir;
  bool stabil;
  unsigned long berubahPadaMs;
};
Tombol tombolMulai = {PIN_TOMBOL_MULAI, HIGH, HIGH, 0};
Tombol tombolSelesai = {PIN_TOMBOL_SELESAI, HIGH, HIGH, 0};

// Mengembalikan true tepat sekali saat tombol baru ditekan.
bool tombolBaruDitekan(Tombol &t) {
  bool terbaca = digitalRead(t.pin);
  unsigned long sekarang = millis();
  if (terbaca != t.terbacaTerakhir) {
    t.terbacaTerakhir = terbaca;
    t.berubahPadaMs = sekarang;
  }
  if (sekarang - t.berubahPadaMs >= DEBOUNCE_MS && terbaca != t.stabil) {
    t.stabil = terbaca;
    return t.stabil == LOW;  // INPUT_PULLUP: ditekan = LOW
  }
  return false;
}

unsigned long totalDurasiMs() {
  return DURASI_JAM * MS_PER_JAM;
}

// Sisa waktu hitung mundur dalam milidetik (0 bila habis).
unsigned long sisaMs() {
  unsigned long berlalu = millis() - mulaiPadaMs;
  unsigned long total = totalDurasiMs();
  return berlalu >= total ? 0 : total - berlalu;
}

// Berapa jam penuh yang sudah berlalu (0..DURASI_JAM).
unsigned long jamBerlalu() {
  return (millis() - mulaiPadaMs) / MS_PER_JAM;
}

void aturLedJam(unsigned long jamSudahBerlalu) {
  for (int i = 0; i < JUMLAH_LED; i++) {
    bool nyala = (unsigned long)(i + 1) <= jamSudahBerlalu;
    digitalWrite(PIN_LED_JAM[i], nyala ? HIGH : LOW);
  }
}

void matikanSemuaKeluaran() {
  for (int i = 0; i < JUMLAH_LED; i++) digitalWrite(PIN_LED_JAM[i], LOW);
  digitalWrite(PIN_BUZZER, LOW);
}

void gambarLayar() {
  layar.clearDisplay();
  layar.setTextColor(SSD1306_WHITE);
  if (keadaan == SIAGA) {
    layar.setTextSize(1);
    layar.setCursor(0, 0);
    layar.println("PENGINGAT MAGIC COM");
    layar.setTextSize(3);
    layar.setCursor(0, 20);
    layar.print(DURASI_JAM);
    layar.println(" JAM");
    layar.setTextSize(1);
    layar.setCursor(0, 52);
    layar.println("Tekan MULAI saat warm");
  } else if (keadaan == MENGHITUNG) {
    unsigned long sisa = sisaMs();
    unsigned long jam = sisa / MS_PER_JAM;
    unsigned long menit = (sisa % MS_PER_JAM) / MS_PER_MENIT;
    unsigned long detik = (sisa % MS_PER_MENIT) / MS_PER_DETIK;
    layar.setTextSize(1);
    layar.setCursor(0, 0);
    layar.println("SISA WAKTU");
    layar.setTextSize(3);
    layar.setCursor(0, 16);
    layar.printf("%lu:%02lu:%02lu", jam, menit, detik);
    layar.setTextSize(1);
    layar.setCursor(0, 52);
    layar.printf("Berlalu %lu dari %lu jam", jamBerlalu(), DURASI_JAM);
  } else {  // ALARM
    layar.setTextSize(2);
    layar.setCursor(0, 4);
    layar.println("WAKTU");
    layar.println("HABIS!");
    layar.setTextSize(1);
    layar.setCursor(0, 44);
    layar.println("Pindahkan nasi sekarang");
    layar.setCursor(0, 56);
    layar.println("Tekan SELESAI");
  }
  layar.display();
}

void mulaiHitung() {
  mulaiPadaMs = millis();
  keadaan = MENGHITUNG;
  matikanSemuaKeluaran();
  gambarLayar();
}

void berhentiKeSiaga() {
  keadaan = SIAGA;
  matikanSemuaKeluaran();
  gambarLayar();
}

// Pola alarm non-blocking: buzzer bunyi/diam + LED berkedip.
void jalankanAlarm() {
  unsigned long fase = millis() % POLA_BUZZER_MS;
  digitalWrite(PIN_BUZZER, fase < BUNYI_MS ? HIGH : LOW);
  bool kedipNyala = (millis() / KEDIP_LED_MS) % 2 == 0;
  for (int i = 0; i < JUMLAH_LED; i++) {
    digitalWrite(PIN_LED_JAM[i], kedipNyala ? HIGH : LOW);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (!layar.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("OLED SSD1306 tidak ditemukan di 0x3C");
    while (true) delay(1000);  // berhenti: periksa wiring I2C
  }
  for (int i = 0; i < JUMLAH_LED; i++) {
    pinMode(PIN_LED_JAM[i], OUTPUT);
    digitalWrite(PIN_LED_JAM[i], LOW);
  }
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_TOMBOL_MULAI, INPUT_PULLUP);
  pinMode(PIN_TOMBOL_SELESAI, INPUT_PULLUP);
  gambarLayar();
  Serial.println("Pengingat magic com siap. Tekan MULAI saat warm.");
}

void loop() {
  bool mulaiDitekan = tombolBaruDitekan(tombolMulai);
  bool selesaiDitekan = tombolBaruDitekan(tombolSelesai);

  if (selesaiDitekan && keadaan != SIAGA) {
    berhentiKeSiaga();  // batalkan hitung / matikan alarm
    return;
  }
  if (mulaiDitekan && keadaan == SIAGA) {
    mulaiHitung();
    return;
  }

  if (keadaan == MENGHITUNG) {
    if (sisaMs() == 0) {
      keadaan = ALARM;
      gambarLayar();
      Serial.println("4 jam habis: pindahkan nasi sekarang.");
    } else {
      aturLedJam(jamBerlalu());
    }
  } else if (keadaan == ALARM) {
    jalankanAlarm();
  }

  // Gambar ulang layar berkala supaya detik berjalan.
  if (millis() - gambarTerakhirMs >= SEGAR_LAYAR_MS) {
    gambarTerakhirMs = millis();
    if (keadaan == MENGHITUNG) gambarLayar();
  }
}
