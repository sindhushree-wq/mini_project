#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL36aFtZIZj"
#define BLYNK_TEMPLATE_NAME "A smart IoT based poultry farming"
#define BLYNK_AUTH_TOKEN "Y90mLu6aPSpRaGDrIdGvKb7g9GNT2iZL"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// ================= WIFI =================
char ssid[] = "Sinchana A34";
char pass[] = "sinchu_121";

// ================= DHT SENSOR =================
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ================= PINS =================
#define LDR_PIN 34
#define MQ135_PIN 35
#define BUZZER_PIN 25

// ================= BUZZER LOGIC =================
// ACTIVE LOW BUZZER
#define BUZZER_ON  LOW
#define BUZZER_OFF HIGH

// ================= THRESHOLDS =================
float tempThreshold = 35.0;   // Temperature Threshold
float humThreshold  = 80.0;   // Humidity Threshold

// LDR Threshold (0 - 4095)
int ldrThreshold = 3000;

// GAS Threshold (0 - 4095)
int gasThreshold = 1500;

// ================= ALERT FLAG =================
bool alertSent = false;

BlynkTimer timer;

// ================= SENSOR FUNCTION =================
void sendSensorData() {

  // Read DHT
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  // Retry if failed
  if (isnan(temp) || isnan(hum)) {

    Serial.println("DHT read failed! Retrying...");
    delay(2000);

    temp = dht.readTemperature();
    hum  = dht.readHumidity();

    if (isnan(temp) || isnan(hum)) {
      Serial.println("DHT failed again!");
      return;
    }
  }

  // Read Analog Sensors
  int ldrValue = analogRead(LDR_PIN);
  int mq135Value = analogRead(MQ135_PIN);

  // Convert to Percentage
  float lightLevel = map(ldrValue, 0, 4095, 0, 100);
  float airQuality = map(mq135Value, 0, 4095, 0, 100);

  // ================= SEND DATA TO BLYNK =================
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, hum);
  Blynk.virtualWrite(V2, lightLevel);
  Blynk.virtualWrite(V3, airQuality);

  // ================= SERIAL MONITOR =================
  Serial.printf("Temp: %.2f °C | Hum: %.2f %% | LDR: %d | GAS: %d | Light: %.2f %% | Air: %.2f %%\n",
                temp, hum, ldrValue, mq135Value, lightLevel, airQuality);

  // ================= ALERT CONDITIONS =================
  bool tempAlert = temp > tempThreshold;
  bool humAlert  = hum > humThreshold;
  bool ldrAlert  = ldrValue > ldrThreshold;
  bool gasAlert  = mq135Value > gasThreshold;

  // ================= ALERT SYSTEM =================
  if (tempAlert || humAlert || ldrAlert || gasAlert) {

    // Turn Buzzer ON
    digitalWrite(BUZZER_PIN, BUZZER_ON);

    // Send Notification Once
    if (!alertSent) {

      if (tempAlert) {
        Serial.println("⚠️ High Temperature Alert");
        Blynk.logEvent("alert", "⚠️ High Temperature Detected!");
      }

      if (humAlert) {
        Serial.println("⚠️ High Humidity Alert");
        Blynk.logEvent("alert", "⚠️ High Humidity Detected!");
      }

      if (ldrAlert) {
        Serial.println("⚠️ LDR Threshold Crossed");
        Blynk.logEvent("alert", "⚠️ Light Level Threshold Crossed!");
      }

      if (gasAlert) {
        Serial.println("⚠️ Harmful Gas Detected");
        Blynk.logEvent("alert", "⚠️ Harmful Gas Detected!");
      }

      alertSent = true;
    }

  } else {

    // Turn Buzzer OFF
    digitalWrite(BUZZER_PIN, BUZZER_OFF);

    // Send Normal Notification
    if (alertSent) {

      Serial.println("✅ Conditions Back to Normal");
      Blynk.logEvent("normal", "✅ All Conditions Normal");

      alertSent = false;
    }
  }
}

// ================= BLYNK RECONNECT =================
void checkBlynk() {

  if (!Blynk.connected()) {

    Serial.println("Reconnecting to Blynk...");
    Blynk.connect();
  }
}

// ================= SETUP =================
void setup() {

  Serial.begin(115200);

  // Buzzer Setup
  pinMode(BUZZER_PIN, OUTPUT);

  // Keep buzzer OFF initially
  digitalWrite(BUZZER_PIN, BUZZER_OFF);

  delay(500);

  // Start DHT
  dht.begin();

  // Connect Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Timers
  timer.setInterval(5000L, sendSensorData);
  timer.setInterval(10000L, checkBlynk);
}

// ================= LOOP =================
void loop() {

  Blynk.run();
  timer.run();
}