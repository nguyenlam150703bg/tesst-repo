#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"
#include "MPU6050.h"

// ==============================
// Thông tin WiFi
// ==============================
const char* ssid = "TP-LINK_0D99";
const char* password = "12341234";

// ==============================
// Thông tin ThingsBoard
// ==============================
const char* tb_token = "yen8bDzHGnqrVqPHMLcu";  // Access token
const char* mqtt_server = "demo.thingsboard.io";
const int mqtt_port = 1883;

// ==============================
// MQTT client
// ==============================
WiFiClient espClient;
PubSubClient client(espClient);

// ==============================
// DHT22
// ==============================
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ==============================
// MPU6050
// ==============================
MPU6050 mpu;

// ====== Kết nối WiFi ======
void connectWiFi() {
  //Serial.println("Đang kết nối WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\n✔ WiFi đã kết nối!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// ====== Kết nối MQTT ======
void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Kết nối MQTT...");
    if (client.connect("ESP32_Device", tb_token, NULL)) {
      Serial.println("✔ Thành công!");
    } else {
      Serial.print("❌ Thất bại. Mã lỗi = ");
      Serial.println(client.state());
      Serial.println("Thử lại sau 3 giây...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  connectWiFi();
  client.setServer(mqtt_server, mqtt_port);
  reconnectMQTT();

  // Khởi tạo cảm biến
  dht.begin();
  Wire.begin();
  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("❌ Lỗi kết nối MPU6050!");
    while (1);
  }
  Serial.println("✔ MPU6050 sẵn sàng!");
}

void loop() {
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  // ====== Đọc dữ liệu DHT22 ======
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // ====== Đọc dữ liệu MPU6050 ======
  int16_t ax_raw, ay_raw, az_raw;
  int16_t gx_raw, gy_raw, gz_raw;
  mpu.getMotion6(&ax_raw, &ay_raw, &az_raw, &gx_raw, &gy_raw, &gz_raw);

  // Chuyển đổi ra giá trị thực
  float ax = ax_raw / 16384.0;  // gia tốc theo g
  float ay = ay_raw / 16384.0;
  float az = az_raw / 16384.0;

  float gx = gx_raw / 131.0;   // góc quay theo °/s
  float gy = gy_raw / 131.0;
  float gz = gz_raw / 131.0;

  // Kiểm tra dữ liệu DHT22
  if (isnan(h) || isnan(t)) {
    Serial.println(F("Failed to read from DHT sensor!"));
  } else {
    // ====== Tạo JSON payload ======
    String payload = "{";
    payload += "\"temperature\":" + String(t) + ",";
    payload += "\"humidity\":" + String(h) + ",";
    payload += "\"ax\":" + String(ax) + ",";
    payload += "\"ay\":" + String(ay) + ",";
    payload += "\"az\":" + String(az) + ",";
    payload += "\"gx\":" + String(gx) + ",";
    payload += "\"gy\":" + String(gy) + ",";
    payload += "\"gz\":" + String(gz);
    payload += "}";

    Serial.print("Gửi Telemetry: ");
    Serial.println(payload);

    client.publish("v1/devices/me/telemetry", payload.c_str());
  }

  delay(500);
}
