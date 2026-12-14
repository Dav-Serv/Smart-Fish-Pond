#include <Arduino.h>

const int PH_PIN = 4; // GPIO 4 (ADC1) sesuai skema
const float R1 = 1000.0;
const float R2 = 2000.0;
const float DIVIDER_RATIO = R2 / (R1 + R2); // 0.6667

// Variabel kalibrasi (update setelah ukur 2 cairan buffer)
float slope = -5.70;
float intercept = 21.34;

// Variabel filter penghalus (EMA)
float filtered_adc = 0;
bool first_read = true;
const float ALPHA = 0.2; // Makin kecil (misal 0.1), makin halus dan stabil

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
}

void loop() {
  const int SAMPLES = 100;
  int buffer_arr[SAMPLES];

  // Ambil 100 sampel dengan jeda singkat
  for (int i = 0; i < SAMPLES; i++) {
    buffer_arr[i] = analogRead(PH_PIN);
    delay(10);
  }

  // Urutkan sampel (Bubble/Insertion sort) untuk membuang noise lonjakan
  for (int i = 0; i < SAMPLES - 1; i++) {
    for (int j = i + 1; j < SAMPLES; j++) {
      if (buffer_arr[i] > buffer_arr[j]) {
        int temp = buffer_arr[i];
        buffer_arr[i] = buffer_arr[j];
        buffer_arr[j] = temp;
      }
    }
  }

  // Ambil rata-rata 40 sampel tengah (indeks 30 s/d 69)
  unsigned long avg_val = 0;
  for (int i = 30; i < 70; i++) {
    avg_val += buffer_arr[i];
  }
  float current_adc = avg_val / 40.0;

  // Terapkan filter EMA agar tidak melompat-lompat
  if (first_read) {
    filtered_adc = current_adc;
    first_read = false;
  } else {
    filtered_adc = (ALPHA * current_adc) + ((1.0 - ALPHA) * filtered_adc);
  }

  float v_gpio = (filtered_adc / 4095.0) * 3.3;
  float v_sensor = v_gpio / DIVIDER_RATIO;
  float ph_value = (slope * v_sensor) + intercept;

  Serial.print("ADC: "); Serial.print(filtered_adc, 1);
  Serial.print(" | V_GPIO4: "); Serial.print(v_gpio, 3);
  Serial.print(" V | V_Sensor(Po): "); Serial.print(v_sensor, 3);
  Serial.print(" V | pH: "); Serial.println(ph_value, 2);
}