#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ===== WIFI & MQTT =====
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// ===== PIN =====
#define DHT_PIN 4
#define PIR_PIN 13
#define LED_PIN 2
#define BUZZER_PIN 14

// ===== OBJECT =====
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT22);

// ===== TIME =====
unsigned long lastTime = 0;
const long interval = 3000;

// ===== WIFI =====
void setup_wifi() {
  Serial.print("Connecting WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" OK");
}

// ===== MQTT RECONNECT =====
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting MQTT...");
    String clientId = "ESP32_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" OK");
    } else {
      Serial.print("Failed: ");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();
  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
}

// ===== LOOP =====
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();
  if (now - lastTime > interval) {
    lastTime = now;

    // ===== READ SENSOR =====
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    int pir = digitalRead(PIR_PIN);

    // ===== DHT CHECK =====
    if (isnan(temp) || isnan(hum)) {
      Serial.println("DHT Error!");
      return;
    }

    // ===== DISPLAY =====
    Serial.println("=========");
    Serial.print("Temp: "); Serial.println(temp);
    Serial.print("Hum: "); Serial.println(hum);

    // ===== SECURITY LOGIC =====
    if (pir == HIGH) {
      Serial.println("⚠️ PHÁT HIỆN NGƯỜI!");

      digitalWrite(LED_PIN, HIGH);
      digitalWrite(BUZZER_PIN, HIGH);

      client.publish("farm/security", "MOTION_DETECTED");
    } else {
      Serial.println("✔️ AN TOÀN");

      digitalWrite(LED_PIN, LOW);
      digitalWrite(BUZZER_PIN, LOW);

      client.publish("farm/security", "SAFE");
    }

    // ===== SEND DATA =====
    client.publish("farm/temp", String(temp).c_str());
    client.publish("farm/hum", String(hum).c_str());
  }
}
