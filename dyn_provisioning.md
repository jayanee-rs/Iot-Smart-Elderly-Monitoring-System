##Here is the complete C++ firmware for the PIR Motion Detection Node with integrated dynamic provisioning using the WiFiManager library.

When powered on by your 2600 mAh LiPo battery, the ESP32 will attempt to join a saved network. If it cannot find one or fails to connect, it will start a Wi-Fi hotspot named ElderlyCare-Node-AP. You can connect to this network on your phone or PC, select your home Wi-Fi, and save the password through a pop-up page.

##Required Libraries in Arduino IDE

Before compiling this sketch, open Tools > Manage Libraries... in Arduino IDE and install:

    WiFiManager by tzapu (Handles the dynamic provisioning captive portal).

    PubSubClient by Nick O'Leary (Handles MQTT communication).

    ArduinoJson by Benoît Blanchon (Handles JSON formatting).
	

##How to Test Dynamic Provisioning

    Flash the code to your ESP32 board.

    Power the node on using your 2600 mAh LiPo battery.

    On your phone or laptop, open Wi-Fi settings and look for the network ElderlyCare-Node-AP.

    Connect to it (Password: setup1234).

    A page will pop up automatically (or navigate to 192.168.4.1 in your mobile browser).

    Tap Configure WiFi, choose your local home Wi-Fi network, type your password, and hit Save.

    The ESP32 will save the credentials to its onboard flash memory, close the hotspot, and connect to your home Wi-Fi!