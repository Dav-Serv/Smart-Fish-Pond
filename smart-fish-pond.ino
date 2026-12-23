const int RELAY_PIN = 46; // Sesuaikan jika pakai GPIO lain

// Kebanyakan modul relay biru adalah ACTIVE LOW (LOW = NYALA, HIGH = MATI)
// Jika nanti terbalik, tinggal tukar nilai LOW dan HIGH di bawah ini.
const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

void setup() {
  Serial.begin(115200);
  
  // Set kondisi awal MATI sebelum dijadikan OUTPUT agar tidak bunyi klik saat booting
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);
  
  Serial.println("=== UJI COBA RELAY POMPA AIR ===");
}

void loop() {
  Serial.println("Pompa: NYALA (ON)");
  digitalWrite(RELAY_PIN, RELAY_ON);
  delay(5000); // Nyala 5 detik

  Serial.println("Pompa: MATI (OFF)");
  digitalWrite(RELAY_PIN, RELAY_OFF);
  delay(5000); // Mati 5 detik
}