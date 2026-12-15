#include <WiFi.h>
#include <PubSubClient.h>

// ============================================================================
// NETWORK & MQTT CONFIGURATION
// ============================================================================
const char* ssid          = "SSID";          // Replace with your Wi-Fi SSID
const char* password      = "password";      // Replace with your Wi-Fi Password
const char* mqtt_server   = "192.168.50.216"; // Central Raspberry Pi Broker IP
const int   mqtt_port     = 1883;

// Standardized MQTT Topic Hierarchy: <domain>/<location>/<device>/<sensor>
const char* TOPIC_BED     = "elderly/room1/bed/occupancy";

// ============================================================================
// HARDWARE & TIMING THRESHOLDS
// ============================================================================
const int FSR_PIN           = 34;   // Analog Input Pin (GPIO 34)
const int BED_THRESHOLD     = 500;  // ADC threshold (below = unpressed / bed empty)
const unsigned long EXIT_DELAY = 5000; // Debounce timer (5 seconds) before triggering exit

// State Tracking Variables
bool in_bed            = false;
bool monitoring_exit   = false;
unsigned long exit_time = 0;

WiFiClient espClient;
PubSubClient client(espClient);

/**
 * Connects to local Wi-Fi router.
 */
void setup_wifi() {
  delay(10);
  Serial.print("[Wi-Fi] Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[Wi-Fi] Connected!");
}

/**
 * Ensures active MQTT connection with client identification.
 */
void reconnect() {
  while (!client.connected()) {
    Serial.print("[MQTT] Connecting Bed Node...");
    if (client.connect("ESP32_Bed_Node")) {
      Serial.println(" Connected!");
    } else {
      Serial.print(" Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Retrying in 5 seconds...");
      delay(5000);
    }
  }
}

/**
 * Helper function to publish dynamic JSON state updates to MQTT
 */
void publishBedState(int raw_val, bool occupied, const char* status_msg) {
  String payload = "{\"node\":\"fsr_pad\",\"raw_adc\":" + String(raw_val) +
                   ",\"in_bed\":" + String(occupied ? "true" : "false") +
                   ",\"status\":\"" + String(status_msg) + "\"}";
  
  client.publish(TOPIC_BED, payload.c_str());
  Serial.println("[MQTT] Published: " + payload);
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  
  // Set GPIO 34 ADC attenuation to 11dB (allows full 0V - 3.3V range)
  analogSetPinAttenuation((adc_pins_width_t)FSR_PIN, ADC_11db);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  int fsr_value = analogRead(FSR_PIN);

  // Scenario 1: Patient present on bed sensor
  if (fsr_value > BED_THRESHOLD) {
    if (!in_bed) {
      in_bed = true;
      monitoring_exit = false;
      publishBedState(fsr_value, true, "PATIENT_PRESENT");
    }
  } 
  // Scenario 2: Pressure drops (potential bed exit event)
  else if (in_bed) {
    if (!monitoring_exit) {
      monitoring_exit = true;
      exit_time = millis();
      Serial.println("[FSR] Pressure drop detected. Starting 5s buffer timer...");
    }
    
    // Non-blocking timer check to confirm actual exit
    if (monitoring_exit && (millis() - exit_time >= EXIT_DELAY)) {
      in_bed = false;
      monitoring_exit = false;
      publishBedState(fsr_value, false, "ALERT_BED_EXIT");
    }
  }

  delay(500); // 2 Hz sampling rate
}