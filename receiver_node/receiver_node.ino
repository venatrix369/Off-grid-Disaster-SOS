/*
  RECEIVER NODE - Off-grid Disaster SOS prototype
  Board: ESP32 Dev Module
  Parts: Active buzzer (+ to GPIO 25, - to GND)

  Listens for ESP-NOW alerts from any victim node and sounds the buzzer:
    SOS button alert   -> SOS pattern ( ... --- ... ), repeated
    Earthquake alert   -> fast rapid beeping
  Details are printed on the Serial Monitor (115200 baud).
*/

#include <WiFi.h>
#include <esp_now.h>

#define BUZZER_PIN   25
#define LED_PIN      2
#define ALARM_TIME   5000  // how long the alarm lasts after an alert (ms)

// Message format - MUST be identical to the victim code
typedef struct {
  uint8_t  nodeId;
  uint8_t  alertType;   // 1 = SOS button, 2 = earthquake / motion
  uint32_t msgCount;
  float    shakeValue;
} AlertMessage;

volatile bool newAlert = false;
volatile uint8_t currentType = 0;
AlertMessage incoming;
unsigned long alarmStart = 0;
bool alarmOn = false;

// ---------- Receive callback (works on ESP32 core 2.x and 3.x) ----------
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  const uint8_t *mac = info->src_addr;
#else
void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len != sizeof(AlertMessage)) return;   // ignore unknown packets
  memcpy(&incoming, data, sizeof(incoming));
  currentType = incoming.alertType;
  newAlert = true;
}

void beep(int onMs, int offMs) {
  digitalWrite(BUZZER_PIN, LOW); digitalWrite(LED_PIN, HIGH);
  delay(onMs);
  digitalWrite(BUZZER_PIN, HIGH);  digitalWrite(LED_PIN, LOW);
  delay(offMs);
}

void playSOS() {             // ... --- ...
  for (int i = 0; i < 3; i++) beep(150, 150);
  delay(200);
  for (int i = 0; i < 3; i++) beep(450, 150);
  delay(200);
  for (int i = 0; i < 3; i++) beep(150, 150);
  delay(600);
}

void playQuake() {           // rapid alarm
  for (int i = 0; i < 10; i++) beep(60, 60);
  delay(300);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init FAILED. Restarting...");
    delay(2000);
    ESP.restart();
  }
  esp_now_register_recv_cb(onDataRecv);

  Serial.print("Receiver ready. My MAC: ");
  Serial.println(WiFi.macAddress());


}

void loop() {
  if (newAlert) {
    newAlert = false;
    alarmOn = true;
    alarmStart = millis();

    Serial.println("==============================");
    Serial.print("ALERT from Victim Node "); Serial.println(incoming.nodeId);
    if (incoming.alertType == 1) {
      Serial.println("Type: SOS BUTTON PRESSED");
    } else {
      Serial.print("Type: EARTHQUAKE / MOTION  (shake = ");
      Serial.print(incoming.shakeValue, 2); Serial.println(" g)");
    }
    Serial.print("Message #"); Serial.println(incoming.msgCount);
    Serial.println("==============================");
  }

  if (alarmOn) {
    if (currentType == 1) playSOS();
    else                  playQuake();

    if (millis() - alarmStart > ALARM_TIME) {
      alarmOn = false;
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("Alarm stopped. Waiting for next alert...");
    }
  }
}
