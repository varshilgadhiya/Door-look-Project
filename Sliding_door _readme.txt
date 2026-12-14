
Operating a 12V DC Motor Using L298N Driver and Mobile Application with Firebase Cloud

Introduction

This project demonstrates how to control a “12V DC motor” using an “L298N motor driver” and an “ESP32” microcontroller. The motor operation is controlled via a “mobile application” that interacts with “Firebase Cloud” to issue real-time commands. Two approaches are implemented to fetch Wi-Fi credentials from the user:

1. Using BLE (Bluetooth Low Energy) 
2. Using a Web Page hosted on the ESP32

    • Hardware Requirements

- ESP32 Development Board  
- L298N Motor Driver Module  
- 12V DC Motor  
- Power Supply (for motor)  
- Smartphone with BLE and/or Wi-Fi capabilities  

    •  Software Requirements

- Arduino IDE  
- Firebase Account with Real-Time Database  
- Mobile Application (Custom-built or generic BLE client)  
- Required Arduino Libraries:
  - `BLEDevice.h`
  - `WiFi.h`
  - `IOXhop_FirebaseESP32.h`
  - `EEPROM.h`
  - `WebServer.h` (for Approach 2)

---

    • Features

- Dynamic Wi-Fi Credential Configuration
- Real-Time Motor Control via Firebase
- EEPROM storage for persistent Wi-Fi credentials
- BLE and Web-based configuration options
- Support for Forward, Reverse, and Stop motor commands

    •  Project Structure

 Approach 1: Using BLE to Fetch Wi-Fi Credentials

Workflow:

1. BLE Setup :
   - ESP32 acts as a BLE server to receive SSID and Password.
   - Mobile app sends Wi-Fi credentials over BLE.

2. Store Credentials :
   - Received credentials are stored in EEPROM.

3. Connect to Wi-Fi :
   - BLE is disabled, and ESP32 connects to the network.

4. Initialize Firebase :
   - Connection to Firebase using authentication token and host.

5. Motor Control :
   - ESP32 listens for motor direction commands (`FORWARD`, `REVERSE`, `STOP`) and controls GPIO accordingly.

Key Functions:
- initializeBLE(): Sets up BLE server and services.
- onWrite(): Parses incoming BLE data and saves credentials.
- connectToWiFi(): Attempts Wi-Fi connection using saved credentials.
- initializeFirebase(): Firebase client setup.
- moveMotor(): GPIO pin control for the motor.

Approach 2: Using Web Page to Fetch Wi-Fi Credentials

Workflow:

1. Web Server Setup :
   - ESP32 runs a captive portal at `192.168.4.1` when in AP mode.
   - Users enter Wi-Fi credentials via a hosted HTML form.

2. Store Credentials :
   - ESP32 saves SSID and Password to EEPROM.

3. Connect to Wi-Fi :
   - After restart, ESP32 connects to Wi-Fi using saved credentials.

4. Initialize Firebase & Motor Control :
   - Firebase streaming starts and motor control is handled in real-time.

Key Functions:

- startAccessPoint(): Starts ESP32 in AP mode.
- handleRoot(): Serves HTML form for credential entry.
- handleFormSubmit(): Processes POST request to save credentials.
- restartESP(): Reboots ESP32 to start normal operation.


 Firebase Configuration
1. Go to [Firebase Console](https://console.firebase.google.com)
2. Create a new project.
3. Add a “Realtime Database”.
4. Set up your Firebase ‘Host’ and ‘Authentication Token’.
5. Update these in your Arduino code.


