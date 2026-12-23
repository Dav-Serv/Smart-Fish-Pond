#include <Arduino.h>
#include <WiFi.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ================= 1. KONFIGURASI WIFI =================
const char* WIFI_SSID     = "Akimmm";
const char* WIFI_PASSWORD = "Lagi_rus4k";

// ================= 2. KONFIGURASI PIN =================
const int PH_PIN    = 4;   // GPIO 4 (ADC1) via voltage divider 1k/2k
const int TEMP_PIN  = 15;  // GPIO 15 untuk DS18B20
const int RELAY_PIN = 46;   // GPIO 5 untuk Relay Pompa 220V

// Pengaturan Relay (Active LOW: ON=LOW, OFF=HIGH)
const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

// ================= 3. KALIBRASI SENSOR =================
const float R1 = 1000.0;
const float R2 = 2000.0;
const float DIVIDER_RATIO = R2 / (R1 + R2); // 0.6667

// <-- SESUAIKAN dengan hasil kalibrasi buffer 6.86 & 4.01 kamu
float ph_slope     = -5.70;
float ph_intercept = 21.34;
float filtered_adc = 0;
bool first_ph_read = true;
const float EMA_ALPHA = 0.2;

OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
float temp_offset = 0.0; // <-- SESUAIKAN jika perlu

// ================= 4. AMBANG BATAS ALERT =================
const float PH_MIN   = 6.5;
const float PH_MAX   = 7.5;
const float TEMP_MIN = 22.0;
const float TEMP_MAX = 28.0;

// Status sistem
bool statusPompa = false; // false = OFF, true = ON
unsigned long last_send_time = 0;
const unsigned long SEND_INTERVAL = 2000; // Kirim data tiap 2 detik

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  // Set relay OFF saat boot agar pompa tidak menyala sendiri
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);

  // Inisialisasi DS18B20
  pinMode(TEMP_PIN, INPUT_PULLUP);
  sensors.begin();
  sensors.setResolution(12);

  // Koneksi WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung! IP: " + WiFi.localIP().toString());
}

float bacaPH() {
  const int SAMPLES = 100;
  int buf[SAMPLES];

  for (int i = 0; i < SAMPLES; i++) {
    buf[i] = analogRead(PH_PIN);
    delay(5);
  }

  for (int i = 0; i < SAMPLES - 1; i++) {
    for (int j = i + 1; j < SAMPLES; j++) {
      if (buf[i] > buf[j]) {
        int temp = buf[i];
        buf[i] = buf[j];
        buf[j] = temp;
      }
    }
  }

  unsigned long sum = 0;
  for (int i = 30; i < 70; i++) sum += buf[i];
  float current_adc = sum / 40.0;

  if (first_ph_read) {
    filtered_adc = current_adc;
    first_ph_read = false;
  } else {
    filtered_adc = (EMA_ALPHA * current_adc) + ((1.0 - EMA_ALPHA) * filtered_adc);
  }

  float v_gpio   = (filtered_adc / 4095.0) * 3.3;
  float v_sensor = v_gpio / DIVIDER_RATIO;
  return (ph_slope * v_sensor) + ph_intercept;
}

float bacaSuhu() {
  pinMode(TEMP_PIN, INPUT_PULLUP);
  sensors.requestTemperatures();
  float raw = sensors.getTempCByIndex(0);
  if (raw == DEVICE_DISCONNECTED_C || raw == -127.0) return -127.0;
  return raw + temp_offset;
}

// Fungsi kontrol pompa (bisa dipanggil dari perintah mobile)
void setPompa(bool nyala) {
  statusPompa = nyala;
  digitalWrite(RELAY_PIN, nyala ? RELAY_ON : RELAY_OFF);
}

void loop() {
  // 1. Cek perintah kontrol pompa dari aplikasi mobile
  // <-- Tempat kode cek perintah dari Firebase / MQTT / HTTP API
  // Contoh hasil: jika mobile kirim true -> setPompa(true);

  // 2. Baca sensor & kirim data ke mobile tiap 2 detik
  if (millis() - last_send_time >= SEND_INTERVAL) {
    last_send_time = millis();

    float ph   = bacaPH();
    float suhu = bacaSuhu();

    // Cek apakah melewati ambang batas (Alert)
    bool alert_ph   = (ph < PH_MIN || ph > PH_MAX);
    bool alert_suhu = (suhu != -127.0) && (suhu < TEMP_MIN || suhu > TEMP_MAX);
    bool is_alert   = alert_ph || alert_suhu;

    String pesan_alert = "NORMAL";
    if (alert_ph && alert_suhu) pesan_alert = "PH DAN SUHU DI LUAR BATAS";
    else if (alert_ph)          pesan_alert = "PH DI LUAR BATAS";
    else if (alert_suhu)        pesan_alert = "SUHU DI LUAR BATAS";

    // Format JSON yang siap dikirim ke backend/mobile
    String payload = "{";
    payload += "\"ph\":" + String(ph, 2) + ",";
    payload += "\"suhu\":" + String(suhu, 2) + ",";
    payload += "\"pompa\":" + String(statusPompa ? "true" : "false") + ",";
    payload += "\"alert\":" + String(is_alert ? "true" : "false") + ",";
    payload += "\"status\":\"" + pesan_alert + "\"";
    payload += "}";

    Serial.println(payload);
    // <-- Di sini nanti panggil fungsi kirim payload ke Firebase / MQTT / REST API
  }
}