/*
  VICTIM NODE - Off-grid Disaster SOS prototype
  Board: ESP32 Dev Module
  Parts: Push button (GPIO 4 -> GND), MPU6050 (SDA 21, SCL 22, VCC 3.3V)

  Sends an alert over ESP-NOW (no WiFi router, no internet, no SIM needed)
  when:
    1) the SOS button is pressed, or
    2) the MPU6050 detects strong shaking (earthquake simulation)

  No extra libraries needed - only what comes with the ESP32 board package.
*/

#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>

// ---------------- PINS ----------------
#define BUTTON_PIN   4      // one leg to GPIO 4, other leg to GND
#define LED_PIN      2      // on-board blue LED (most ESP32 dev boards)
#define SDA_PIN      21
#define SCL_PIN      22
#define MPU_ADDR     0x68   // MPU6050 I2C address (AD0 pin left unconnected / GND)

// ---------------- SETTINGS ----------------
#define NODE_ID            1      // change if you build more victim nodes
#define SHAKE_THRESHOLD    0.40   // in g. Lower = more sensitive. Try 0.3 - 0.8
#define COOLDOWN_MS        3000   // minimum gap between two alerts

// Broadcast address: every ESP-NOW node in range receives it.
// This means you never need to type the receiver's MAC address.
uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Message format - MUST be identical in receiver code
typedef struct {
  uint8_t  nodeId;
  uint8_t  alertType;   // 1 = SOS button, 2 = earthquake / motion
  uint32_t msgCount;
  float    shakeValue;  // how strong the shake was (g)
} AlertMessage;

AlertMessage msg;
uint32_t messageCounter = 0;
unsigned long lastAlertTime = 0;
bool mpuOk = false;

// ---------- MPU6050 helpers (raw I2C, no library) ----------
bool mpuBegin() {
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);   // PWR_MGMT_1 register
  Wire.write(0x00);   // wake up the sensor
  return Wire.endTransmission() == 0;
}

// Returns total acceleration in g (about 1.0 when still)
float readAccelMagnitude() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);   // ACCEL_XOUT_H
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6);
  if (Wire.available() < 6) return 1.0;

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();

  // default range +-2g -> 16384 counts per g
  float x = ax / 16384.0;
  float y = ay / 16384.0;
  float z = az / 16384.0;
  return sqrt(x * x + y * y + z * z);
}

// ---------- Send alert ----------
void sendAlert(uint8_t type, float shake) {
  if (millis() - lastAlertTime < COOLDOWN_MS) return;   // avoid spamming
  lastAlertTime = millis();

  msg.nodeId     = NODE_ID;
  msg.alertType  = type;
  msg.msgCount   = ++messageCounter;
  msg.shakeValue = shake;

  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *)&msg, sizeof(msg));

  Serial.print(type == 1 ? "SOS BUTTON alert" : "EARTHQUAKE alert");
  Serial.print("  #"); Serial.print(messageCounter);
  Serial.println(result == ESP_OK ? "  -> sent" : "  -> SEND FAILED");

  // blink on-board LED so you know it fired
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH); delay(80);
    digitalWrite(LED_PIN, LOW);  delay(80);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // pressed = LOW
  pinMode(LED_PIN, OUTPUT);

  // ESP-NOW needs WiFi in station mode (it does NOT connect to any network)
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init FAILED. Restarting...");
    delay(2000);
    ESP.restart();
  }

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddress, 6);
  peer.channel = 0;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Failed to add broadcast peer");
  }

  mpuOk = mpuBegin();
  Serial.println(mpuOk ? "MPU6050 found" : "MPU6050 NOT found - check wiring (button still works)");
  Serial.println("Victim node ready.");
}

void loop() {
  // 1) Button check (with simple debounce)
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(30);
    if (digitalRead(BUTTON_PIN) == LOW) {
      sendAlert(1, 0);
      while (digitalRead(BUTTON_PIN) == LOW) delay(10);   // wait for release
    }
  }

  // 2) Motion / earthquake check
  if (mpuOk) {
    float mag = readAccelMagnitude();
    float shake = fabs(mag - 1.0);    // remove gravity
    if (shake > SHAKE_THRESHOLD) {
      sendAlert(2, shake);
    }
  }

  delay(20);   // ~50 readings per second
}
