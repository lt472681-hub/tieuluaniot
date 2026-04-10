#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>




// ================= WIFI & MQTT =================
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;




// ================= PIN =================
#define DHT_PIN 4
#define PIR_PIN 13
#define LED_PIN 2
#define BUZZER_PIN 14




// ================= OBJECT =================
WiFiClient espClient;
PubSubClient client(espClient);
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);




// ================= TIMER =================
unsigned long lastTime = 0;
const long interval = 5000;




// ================= WIFI =================
void setup_wifi() {
  Serial.print("Đang kết nối WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);




  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }




  Serial.println("\nWiFi OK!");
}




// ================= CALLBACK =================
void callback(char* topic, byte* payload, unsigned int length) {
  String message;




  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }




  Serial.print("Topic: ");
  Serial.print(topic);
  Serial.print(" | Message: ");
  Serial.println(message);




  if (String(topic) == "farm/light/control") {
    if (message == "ON") {
      digitalWrite(LED_PIN, HIGH);
    } else if (message == "OFF") {
      digitalWrite(LED_PIN, LOW);
    }
  }
}




// ================= MQTT RECONNECT =================
void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối MQTT...");




    String clientId = "ESP32_" + String(random(1000, 9999));




    if (client.connect(clientId.c_str())) {
      Serial.println("OK");
      client.subscribe("farm/light/control");
    } else {
      Serial.print("Lỗi: ");
      Serial.print(client.state());
      Serial.println(" -> thử lại");
      delay(5000);
    }
  }
}




// ================= SETUP =================
void setup() {
  Serial.begin(115200);




  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);




  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);




  dht.begin();




  randomSeed(micros()); // chống trùng clientID




  setup_wifi();




  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}




// ================= LOOP =================
void loop() {
  if (!client.connected()) reconnect();
  client.loop();




  unsigned long now = millis();




  if (now - lastTime >= interval) {
    lastTime = now;




    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    int pir = digitalRead(PIR_PIN);




    if (isnan(temp) || isnan(hum)) {
      Serial.println("Lỗi đọc DHT!");
      return;
    }




    Serial.println("===== DATA =====");
    Serial.print("Temp: "); Serial.println(temp);
    Serial.print("Hum: "); Serial.println(hum);
    Serial.print("PIR: "); Serial.println(pir);




    // ===== SECURITY =====
    String alertMsg;




    if (pir == HIGH) {
      alertMsg = "MOTION_DETECTED";




      // Buzzer nháy
      digitalWrite(BUZZER_PIN, HIGH);
      delay(200);
      digitalWrite(BUZZER_PIN, LOW);




      Serial.println("⚠️ CÓ CHUYỂN ĐỘNG!");
    } else {
      alertMsg = "SAFE";
      digitalWrite(BUZZER_PIN, LOW);
    }




    // ===== MQTT SEND =====
    char tempStr[10];
    char humStr[10];




    dtostrf(temp, 1, 2, tempStr);
    dtostrf(hum, 1, 2, humStr);




    client.publish("farm/env/temp", tempStr);
    client.publish("farm/env/hum", humStr);
    client.publish("farm/security/alert", alertMsg.c_str());
  }
}
