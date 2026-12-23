#include <OneWire.h>
#include <DallasTemperature.h>

const int TEMP_PIN = 15; // GPIO 15
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);

float temp_offset = 0.0;

void setup() {
  Serial.begin(115200);
  
  // Aktifkan resistor pull-up internal ESP32-S3 untuk tes tanpa resistor luar
  pinMode(TEMP_PIN, INPUT_PULLUP);
  
  sensors.begin();
  sensors.setResolution(12);

  Serial.print("Jumlah sensor DS18B20 terdeteksi: ");
  Serial.println(sensors.getDeviceCount());
}

void loop() {
  pinMode(TEMP_PIN, INPUT_PULLUP); // Jaga pull-up tetap aktif
  sensors.requestTemperatures(); 
  float raw_temp = sensors.getTempCByIndex(0);

  if (raw_temp == DEVICE_DISCONNECTED_C || raw_temp == -127.0) {
    Serial.println("ERROR: Sensor masih belum terbaca! Cek sambungan Merah(3V3), Kuning(15), Hitam(GND).");
  } else {
    float calibrated_temp = raw_temp + temp_offset;
    Serial.print("SUKSES! Suhu Mentah: ");
    Serial.print(raw_temp, 2);
    Serial.print(" °C | Terkalibrasi: ");
    Serial.print(calibrated_temp, 2);
    Serial.println(" °C");
  }

  delay(1000);
}