#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFiManager.h>  // Include "WiFiManager" by tzapu from Arduino Library Manager
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- HARDWARE CONFIGURATION ---
#define PIR_PIN 27            // GPIO pin connected to PIR Sensor Output
#define MQTT_SERVER "192.168.50.216" // IP address of your Raspberry Pi Mosquitto Broker
#define MQTT_PORT 1883
#define MQTT_TOPIC "elderly/room1/motion"

// --- SYSTEM OBJECTS ---
WiFiClient espClient;
PubSubClient client(espClient);

// --- STATE MANAGEMENT ---
int lastPirState = LOW;
unsigned long lastMsgTime = 0;
unsigned long lastHeartbeat = 0;
const long heartbeatInterval = 10000; // Send an update every 10 seconds

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT_PULLDOWN);

  Serial.println("\n=== Initializing Motion Node with Dynamic Provisioning ===");

  // --- DYNAMIC WI-FI PROVISIONING ---
  WiFiManager wm;

  // Uncomment the line below if you want to wipe saved Wi-Fi credentials for testing:
  // wm.resetSettings();

  // Custom configuration parameters
  wm.setConfigPortalTimeout(180); // Timeout after 3 minutes if no one configures it

  // Automatically connects using saved credentials.
  // If no credentials exist or connection fails, it launches a Access Point.
  bool res = wm.autoConnect("ElderlyCare-Node-AP", "setup1234");

  if (!res) {
    Serial.println("Failed to connect or portal timed out. Restarting ESP32...");
    delay(3000);
    ESP.restart(); // Restart and try connecting/hosting AP again
  }

  Serial.println("✓ Wi-Fi Connected via Dynamic Provisioning!");
  Serial.print("Node IP Address: ");
  Serial.println(WiFi.localIP());

  // --- MQTT CONFIGURATION ---
  client.setServer(MQTT_SERVER, MQTT_PORT);
}

void reconnectMQTT() {
  // Loop until connected to MQTT Broker
  while (!client.connected()) {
    Serial.print("Connecting to MQTT Broker at ");
    Serial.print(MQTT_SERVER);
    Serial.print("... ");
    
    // Create a unique MQTT Client ID
    String clientId = "ESP32_PIR_Node_";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("Connected!");
      
      // Publish initial boot event
      StaticJsonDocument<128> doc;
      doc["status"] = "online";
      doc["ip"] = WiFi.localIP().toString();
      doc["power"] = "LiPo 2600mAh";
      
      char buffer[128];
      serializeJson(doc, buffer);
      client.publish("elderly/room1/motion/status", buffer);
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Retrying in 5 seconds...");
      delay(5000);
    }
  }
}

void loop() {
  // Ensure Wi-Fi is still alive (WiFiManager handles background reconnects)
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi connection lost. Reconnecting...");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  // Ensure MQTT connection is active
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  // --- PIR SENSOR SAMPLING ---
  int currentPirState = digitalRead(PIR_PIN);
  unsigned long currentMillis = millis();

  // Trigger telemetry only on state change to prevent MQTT topic flooding
  if (currentPirState != lastPirState) {
    lastPirState = currentPirState;
    publishMotionData(currentPirState);
  }

  if (currentMillis - lastHeartbeat >= heartbeatInterval) {
    lastHeartbeat = currentMillis;
    publishMotionData(currentPirState);
  }

  delay(100);
}

void publishMotionData(int pirState) {
  StaticJsonDocument<200> doc;
  doc["node"] = "PIR_Motion_Room1";
  doc["motion_detected"] = (pirState == HIGH);
  doc["raw_signal"] = pirState;
  doc["timestamp_ms"] = millis();

    char jsonBuffer[200];
    serializeJson(doc, jsonBuffer);

    if (client.publish(MQTT_TOPIC, jsonBuffer)) {
      Serial.print("Published Motion Alert -> ");
      Serial.println(jsonBuffer);
    } else {
      Serial.println("Failed to publish MQTT message.");
    }
  }

  delay(100); // 100ms sampling delay
}