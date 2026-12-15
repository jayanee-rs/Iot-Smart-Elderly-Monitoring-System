import sys
import time
import json
import paho.mqtt.client as mqtt

# Network Configuration
BROKER = "192.168.50.216"
PORT = 1883
TOPIC_WILDCARD = "elderly/room1/#"
CLIENT_ID = f"Pi_Monitor_Live_{int(time.time())}"

# System Safety Thresholds
FALL_ACCEL_THRESHOLD = 25.0  # m/s^2

# Shared System State Dictionary
state = {
    "accel": 9.80,
    "fall": False,
    "in_bed": True,
    "bed_adc": 0,
    "bed_status": "NORMAL",
    "motion_active": False,
    "motion_status": "CLEAR"
}

def on_connect(client, userdata, flags, rc, properties=None):
    """Callback when successfully connected to the MQTT Broker."""
    print("\n==================================================")
    print(f" SUCCESS: Connected as {CLIENT_ID}")
    print(f" Subscribing to topic tree: '{TOPIC_WILDCARD}'")
    print("==================================================\n")
    sys.stdout.flush()
    client.subscribe(TOPIC_WILDCARD)

def on_message(client, userdata, msg):
    """Callback triggered on receipt of subscribed MQTT topic messages."""
    payload = msg.payload.decode('utf-8', errors='ignore').strip()
    topic = msg.topic
    timestamp = time.strftime("%H:%M:%S")

    try:
        data = json.loads(payload)
        
        # 1. Parse MPU6050 Fall Node
        if "bed/fall" in topic:
            state["accel"] = float(data.get("accel", 9.8))
            esp_fall = bool(data.get("fall", False))
            pi_fall = state["accel"] > FALL_ACCEL_THRESHOLD
            state["fall"] = esp_fall or pi_fall

        # 2. Parse FSR Bed Occupancy Node
        elif "bed/occupancy" in topic:
            state["in_bed"] = bool(data.get("in_bed", True))
            state["bed_adc"] = int(data.get("raw_adc", 0))
            state["bed_status"] = str(data.get("status", "UNKNOWN"))

        # 3. Parse PIR Motion Detection Node
        elif "motion" in topic:
            state["motion_active"] = bool(data.get("motion", False))
            state["motion_status"] = str(data.get("state", "UNKNOWN"))

    except (json.JSONDecodeError, ValueError) as e:
        print(f"[{timestamp}] [WARNING] Malformed JSON payload on topic {topic}: {payload}")

    # Render Terminal Live Interface
    fall_display = "⚠️  FALL DETECTED!" if state["fall"] else "NORMAL"
    bed_display  = "IN BED" if state["in_bed"] else "🚨 BED EXIT DETECTED!"
    pir_display  = "🏃 MOVEMENT DETECTED" if state["motion_active"] else "CLEAR"

    print(f"[{timestamp}] TOPIC: {topic}")
    print(f"  ├─ [MPU6050] Accel: {state['accel']:>5.2f} m/s² | Status: {fall_display}")
    print(f"  ├─ [FSR Pad]  ADC:   {state['bed_adc']:<5}       | Status: {bed_display}")
    print(f"  └─ [PIR Sens] Motion: {state['motion_status']:<5}       | Status: {pir_display}")
    print("-" * 75)
    sys.stdout.flush()

# Client Initialization & Main Event Loop
try:
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=CLIENT_ID)
except AttributeError:
    client = mqtt.Client(client_id=CLIENT_ID) # Backward compatibility for older paho-mqtt versions

client.on_connect = on_connect
client.on_message = on_message

try:
    client.connect(BROKER, PORT, 60)
    client.loop_forever()
except KeyboardInterrupt:
    print("\n[INFO] Terminating Pi Dashboard...")
    sys.exit(0)