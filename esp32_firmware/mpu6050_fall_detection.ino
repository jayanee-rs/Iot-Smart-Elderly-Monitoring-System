#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ============================================================================
// NETWORK & MQTT CONFIGURATION
// ============================================================================
const char* ssid        = "SSID";          // Replace with your Wi-Fi SSID
const char* password    = "password";      // Replace with your Wi-Fi Password
const char* mqtt_server = "192.168.50.216"; // Central Raspberry Pi Broker IP
const int   mqtt_port   = 1883;

// Standardized MQTT Topic Hierarchy: <domain>/<location>/<device>/<sensor>
const char* TOPIC_FALL  = "elderly/room1/bed/fall";

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_MPU6050 mpu;

// ============================================================================
// SYSTEM THRESHOLDS & PARAMETERS
// ============================================================================
const float FALL_THRESHOLD = 25.0; // Acceleration magnitude threshold in m/s^2

/**
 * Reconnects to Wi-Fi and MQTT broker automatically if connectivity is lost.
 */
void reconnect() {
  while (!client.connected()) {
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[Wi-Fi] Disconnected! Reconnecting...");
      WiFi.begin(ssid, password);
      while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
      }
      Serial.println("\n[Wi-Fi] Reconnected!");
    }

    Serial.print("[MQTT] Connecting to broker...");
    // Generate unique MQTT client ID using ESP32 MAC/random bytes
    String clientId = "ESP32_MPU_Node_";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" Connected successfully!");
    } else {
      Serial.print(" Failed! rc=");
      Serial.print(client.state());
      Serial.println(" Retrying in 5 seconds...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize Wi-Fi in Station Mode
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("[Wi-Fi] Connecting to network");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[Wi-Fi] Connected!");
  Serial.print("[Wi-Fi] Assigned IP: ");
  Serial.println(WiFi.localIP());

  // Configure MQTT
  client.setServer(mqtt_server, mqtt_port);

  // Initialize I2C bus on ESP32 default pins (SDA = GPIO 21, SCL = GPIO 22)
  Wire.begin(21, 22);

  // Initialize MPU6050 at default I2C address 0x68
  if (!mpu.begin(0x68)) {
    Serial.println("[MPU6050] Error: Sensor not found on I2C bus!");
    while (1) { delay(10); }
  }
  Serial.println("[MPU6050] Sensor operational.");

  // Set sensor operational ranges
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // 1. Read IMU events
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // 2. Compute total vector acceleration magnitude: sqrt(a_x^2 + a_y^2 + a_z^2)
  float accel_mag = sqrt(a.acceleration.x * a.acceleration.x +
                         a.acceleration.y * a.acceleration.y +
                         a.acceleration.z * a.acceleration.z);

  bool fall_detected = (accel_mag > FALL_THRESHOLD);

  // 3. Publish telemetric snapshot to MQTT once per second
  static unsigned long lastMsg = 0;
  if (millis() - lastMsg > 1000) {
    lastMsg = millis();

    // Standardized JSON Payload
    String payload = "{\"node\":\"mpu6050\",\"accel\":" + String(accel_mag, 2) + 
                     ",\"fall\":" + String(fall_detected ? "true" : "false") + "}";

    bool published = client.publish(TOPIC_FALL, payload.c_str());
    
    if (published) {
      Serial.println("[MQTT] Published: " + payload);
    } else {
      Serial.println("[MQTT] ERROR: Publish failed!");
    }
  }

  delay(50); // Small delay for execution stability
}