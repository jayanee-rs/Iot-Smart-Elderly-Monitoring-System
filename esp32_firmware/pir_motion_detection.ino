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
const char* TOPIC_MOTION = "elderly/room1/motion";

#define PIR_PIN 34      // Digital Input Pin (GPIO 34)

WiFiClient espClient;
PubSubClient client(espClient);
String last_motion_state = "";

void setup_wifi() {
  delay(10);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void reconnect_mqtt() {
  while (!client.connected()) {
    if (client.connect("ESP32_PIR_Sensor")) {
      Serial.println("[MQTT] PIR Node Connected!");
    } else {
      delay(5000);
    }
  }
}

/**
 * Sends motion state change as a JSON payload over MQTT
 */
void publishMotionState(bool motion_detected, const char* state_str) {
  String payload = "{\"node\":\"pir_sensor\",\"motion\":" + String(motion_detected ? "true" : "false") +
                   ",\"state\":\"" + String(state_str) + "\"}";
  client.publish(TOPIC_MOTION, payload.c_str());
  Serial.println("[MQTT] Published: " + payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) { reconnect_mqtt(); }
  client.loop();

  int motion = digitalRead(PIR_PIN);

  // Edge-Triggered State Checking: Only publish when motion state actually updates
  if (motion == HIGH && last_motion_state != "MOVEMENT_DETECTED") {
    last_motion_state = "MOVEMENT_DETECTED";
    publishMotionState(true, "ACTIVE");
  } else if (motion == LOW && last_motion_state != "NO_MOVEMENT") {
    last_motion_state = "NO_MOVEMENT";
    publishMotionState(false, "CLEAR");
  }

  delay(500); // Poll twice per second
}