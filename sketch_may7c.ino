#include <WiFi.h>
#include <FirebaseESP32.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Konfigurasi WiFi & Firebase
#define WIFI_SSID "nabillanatha"
#define WIFI_PASSWORD "1sampai10"
#define FIREBASE_HOST "https://caisim-project-default-rtdb.asia-southeast1.firebasedatabase.app/"
#define FIREBASE_AUTH "twVhBQwPXWiq91leliodp2yEAmhJT3LXb976JXru"

// Pin Definisi
#define DHTPIN 15
#define DHTTYPE DHT22
#define LDR_MATAHARI 34
#define LDR_GROW 35
#define WATER_L1 32
#define WATER_L2 33
#define RELAY_KIPAS 18
#define RELAY_POMPA 19
#define RELAY_GROW 5

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 20, 4);
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Variabel Kontrol
bool isLogging = true;
int interval = 5000;
unsigned long prevMillis = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  lcd.begin();
  lcd.backlight();
  
  pinMode(RELAY_KIPAS, OUTPUT);
  pinMode(RELAY_POMPA, OUTPUT);
  pinMode(RELAY_GROW, OUTPUT);
  digitalWrite(RELAY_KIPAS, HIGH); // Relay OFF (Active Low)
  digitalWrite(RELAY_POMPA, HIGH);
  digitalWrite(RELAY_GROW, HIGH);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  // 1. Baca Sensor
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int ldrMat = analogRead(LDR_MATAHARI);
  int w1 = digitalRead(WATER_L1);
  int w2 = digitalRead(WATER_L2);

  // 2. Logika Aktuator
  // Kipas
  if (t > 28.0) digitalWrite(RELAY_KIPAS, LOW); 
  else digitalWrite(RELAY_KIPAS, HIGH);

  // Pompa (Lantai 2 butuh air = LOW/0, Lantai 1 ada air = HIGH/1)
  if (w2 == LOW && w1 == HIGH) digitalWrite(RELAY_POMPA, LOW);
  else digitalWrite(RELAY_POMPA, HIGH);

  // Growlight (Mendung/Gelap = Nilai LDR tinggi)
  if (ldrMat > 2000) digitalWrite(RELAY_GROW, LOW);
  else digitalWrite(RELAY_GROW, HIGH);

  // 3. Terima Perintah dari Firebase
  if (Firebase.getBool(fbdo, "/settings/isLogging")) isLogging = fbdo.boolData();
  if (Firebase.getInt(fbdo, "/settings/interval")) interval = fbdo.intData();

  // 4. Kirim Data ke Firebase
  if (isLogging && (millis() - prevMillis > interval)) {
    prevMillis = millis();
    FirebaseJson json;
    json.set("suhu", t);
    json.set("kelembaban", h);
    json.set("ldr_matahari", ldrMat);
    json.set("water_lvl1", w1);
    json.set("water_lvl2", w2);
    json.set("timestamp", "/.sv"); // Server Timestamp
    Firebase.updateNode(fbdo, "/monitoring", json);
    
    // Update LCD
    lcd.clear();
    lcd.setCursor(0,0); lcd.print("Temp: "); lcd.print(t);
    lcd.setCursor(0,1); lcd.print("Hum: "); lcd.print(h);
  }
}