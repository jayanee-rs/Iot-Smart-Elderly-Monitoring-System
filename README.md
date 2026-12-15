# 🏥 Real-Time Multi-Sensor Elderly & Patient Monitoring System

> An end-to-end, edge-computing IoT solution for continuous health and safety monitoring built using battery-powered ESP32 sensor nodes, an MQTT message broker, and a central Python dashboard on a Raspberry Pi.

---

## 📌 Project Overview
This project addresses critical challenges in elderly care and remote patient monitoring by providing real-time telemetry for fall detection, bed occupancy tracking, and ambient room motion detection. 

By distributing tasks across dedicated ESP32 microcontrollers communicating over MQTT, the system guarantees high edge responsiveness, low latency, and asynchronous event processing on a centralized Raspberry Pi dashboard. Each standalone sensor node is designed for untethered mobility, powered by an onboard **3.7V 2600 mAh LiPo battery** connected via a TP4056 charger and 5V step-up boost converter.

---

## 📐 Overall System Architecture

![Overall System Architecture](assets/overall_system_diagram.svg)

### Technical Design Highlights
* **Distributed Edge Computing:** Independent microcontrollers isolate sensor polling routines to eliminate latency cross-talk.
* **Non-Blocking Debouncing:** Time-based software debouncing (`millis()`) prevents false-positive alerts caused by routine movement in bed.
* **Standardized Telemetry:** All nodes publish structured JSON payloads over a hierarchical MQTT topic structure (`elderly/room1/...`).

---

## 🛈 Tech Stack & Bill of Materials

### Software & Protocols
* **Firmware:** C++ / Arduino Framework (ESP32)
* **Libraries:** `PubSubClient`, `Adafruit_MPU6050`, `Adafruit_Sensor`, `Wire`, `WiFi`
* **Central Broker:** Eclipse Mosquitto MQTT Server
* **Dashboard:** Python 3 (`paho-mqtt`)
* **Protocol:** MQTT over TCP/IP

### Hardware Components
| Component | Quantity | Role / Purpose |
| :--- | :---: | :--- |
| **ESP32 Dev Board** | 3 | Edge Controller Nodes (Wi-Fi 802.11 b/g/n) |
| **MPU6050** | 1 | 6-Axis Motion / Fall Detection Accelerometer |
| **Force Sensitive Resistor (FSR)** | 1 | Bed Occupancy Sensor Pad |
| **PIR Sensor** | 1 | Ambient Room Motion Detection |
| **10kΩ Resistor** | 1 | Pull-Down Resistor for FSR Voltage Divider |
| **LiPo Battery (3.7V 2600 mAh)** | 3 | Dedicated power source for mobile ESP32 nodes |
| **TP4056 + Boost Converter** | 3 | Battery charging & 3.7V-to-5V step-up power management |
| **Raspberry Pi** | 1 | MQTT Broker & Live Terminal Dashboard Host |

---

## 🔌 Hardware Schematics & Module Wiring

### Node Circuit Schematics
| Node | Schematic Diagram |
| :--- | :--- |
| **Node 1: Fall Detection** | ![MPU6050 Wiring](assets/mpu6050_circuit.svg) |
| **Node 2: Bed Occupancy** | ![FSR Wiring](assets/fsr_circuit.svg) |
| **Node 3: Motion Sensor** | ![PIR Wiring](assets/pir_circuit.svg) |

---

## 🛠️ Repository Structure & Source Modules

```text
├── assets/                        # SVG Schematics & Visual Diagrams
│   ├── overall_system_diagram.svg
│   ├── mpu6050_circuit.svg
│   ├── fsr_circuit.svg
│   └── pir_circuit.svg
├── esp32_firmware/
│   ├── mpu6050_fall_detection.ino # IMU Vector calculation & impact alert node
│   ├── fsr_bed_occupancy.ino      # Pressure thresholding & bed-exit buffer node
│   └── pir_motion_detection.ino   # Edge-triggered spatial motion node
└── pi_dashboard/
    └── monitor.py                 # Live multi-topic subscriber CLI dashboard
```

## Firmware Description
1. **mpu6050_fall_detection.ino**: Calculates continuous spatial vector magnitude $accel\_mag = \sqrt{a_x^2 + a_y^2 + a_z^2}$. Triggers alert when impact exceeds $25.0 \text{ m/s}^2$.
2. **fsr_bed_occupancy.ino**: Measures dynamic analog pressure resistance. Implements a 5-second non-blocking countdown buffer upon pressure loss before triggering a bed exit alert.
3. **pir_motion_detection.ino**: Tracks state transitions from digital PIR sensor, suppressing duplicate message floods over MQTT.
4. **monitor.py**: A unified subscriber processing `elderly/room1/#` topics, rendering a clean live console update on event changes.

##⚡ Setup & Deployment Guide

	1. Hardware Power & Wiring
		1. Connect each 3.7V 2600 mAh LiPo battery to the B+ and B- terminals of a TP4056 charging module.
		2. Connect the TP4056 output (OUT+/OUT-) to the input of a 5V step-up boost converter.
		3. Wire the 5V boost output to the ESP32 5V (or VIN) and GND pins.
		4. Wire sensor modules to each ESP32 board according to the pinout diagrams in the assets/ directory.
	
	2. ESP32 Firmware Flashing
		1. Open Arduino IDE or VS Code with the PlatformIO extension.
		2. Install the required libraries via Library Manager:
			PubSubClient (by Nick O'Leary)
			Adafruit MPU6050
			Adafruit Unified Sensor
		3. Update SSID, PASSWORD, and MQTT_SERVER IP variables in each firmware .ino file.
		4. Select board ESP32 Dev Module and flash each node individually over USB.
	
	3. Raspberry Pi Broker & Dashboard Setup
Update package lists and install the Mosquitto MQTT broker and utilities:
```bash
sudo apt update && sudo apt install mosquitto mosquitto-clients -y
```


Enable and start the Mosquitto service:
```bash
sudo systemctl enable mosquitto
sudo systemctl start mosquitto
```

Configure Mosquitto to allow local network connections (edit /etc/mosquitto/mosquitto.conf):
```text
listener 1883
allow_anonymous true
```


Restart the MQTT service:
```bash
sudo systemctl restart mosquitto
```

Install Python MQTT dependency and launch the live monitoring console:
```bash
pip3 install paho-mqtt
python3 pi_dashboard/monitor.py
```
---

## 🚀 Future Roadmap
* [ ] **Dynamic Provisioning:** Integrate WiFiManager so Wi-Fi credentials can be configured via captive portal without re-flashing.
* [ ] **Power Optimization:** Implement ESP32 Deep Sleep modes (`esp_deep_sleep_start()`) and ULP co-processor wake-ups to extend 2600 mAh LiPo battery lifespan.
* [ ] **Web UI & Alerts:** Upgrade the terminal dashboard to a web interface (Flask / Grafana) with SMS/Email notifications via Twilio or Pushbullet.