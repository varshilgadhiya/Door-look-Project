#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include <IOXhop_FirebaseESP32.h>  // Make sure this is the correct library version for your use

// Firebase configuration
#define FIREBASE_HOST "door-control-e7e38-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "jV8aXx1LXkcBqZvfrjav15hZkffP2kZAgHQQB6yo"

// Pin definitions for motor control
#define EN1 23
#define IN1 22
#define IN2 21

// Motor control states
#define STOP 0
#define FORWARD 1
#define REVERSE 2

// Define door positions and corresponding delay times
#define NUM_POSITIONS 3
const int positions[NUM_POSITIONS] = {6, 10, 20};
const int delays[NUM_POSITIONS] = {6000, 10000, 20000};

// Firebase paths
#define FORWARD_STATUS_PATH "/FORWARD_STATUS/"
#define REVERSE_STATUS_PATH "/REVERSE_STATUS/"

// Web server
WebServer server(80);

// Wi-Fi credentials
String ssid = "";
String password = "";

// Function prototypes
void control_motor(int direction);
void moveMotor(int direction, int position);
int getDelay(int position);
void handleForwardStatus(const String &key, const String &data);
void handleReverseStatus(const String &key, const String &data);
void handleFirebaseStream(FirebaseStream stream);
void updateFirebaseState(const String &path, const String &key, const String &state);
void saveWiFiCredentials(const String &ssid, const String &password);
bool loadWiFiCredentials(String &ssid, String &password);

// Handle Firebase stream updates
void handleFirebaseStream(FirebaseStream stream) {
    Serial.println("handleFirebaseStream");
    String path = stream.getPath();
    String data = stream.getDataString();

    // Print path and data for debugging
    Serial.print("Path: ");
    Serial.println(path);
    Serial.print("Data: ");
    Serial.println(data);

    // Handle empty path or data
    if (path.isEmpty() || data.isEmpty()) {
        Serial.println("Received empty path or data.");
        return;
    }

    // Handle paths for forward and reverse statuses
    if (path.startsWith(FORWARD_STATUS_PATH)) {
        // Extract key from path
        String key = path.substring(path.lastIndexOf("/") + 1);
        Serial.print("Forward status key: ");
        Serial.println(key);
        handleForwardStatus(key, data);
    } else if (path.startsWith(REVERSE_STATUS_PATH)) {
        // Extract key from path
        String key = path.substring(path.lastIndexOf("/") + 1);
        Serial.print("Reverse status key: ");
        Serial.println(key);
        handleReverseStatus(key, data);
    } else {
        Serial.print("Unhandled path: ");
        Serial.println(path);
    }
}

void handleForwardStatus(const String &key, const String &data) {
    Serial.print("Handling Forward Status for ");
    Serial.print(key);
    Serial.print(" with data ");
    Serial.println(data);

    // Handle based on the key
    if (data == "1") {
        if (key == "10cm_F") {
            moveMotor(FORWARD, 10);
        } else if (key == "20cm_F") {
            moveMotor(FORWARD, 20);
        } else if (key == "6cm_F") {
            moveMotor(FORWARD, 6);
        }
    }
}

void handleReverseStatus(const String &key, const String &data) {
    Serial.print("Handling Reverse Status for ");
    Serial.print(key);
    Serial.print(" with data ");
    Serial.println(data);

    // Handle based on the key
    if (data == "1") {
        if (key == "10cm_R") {
            moveMotor(REVERSE, 10);
        } else if (key == "20cm_R") {
            moveMotor(REVERSE, 20);
        } else if (key == "6cm_R") {
            moveMotor(REVERSE, 6);
        }
    }
}

void moveMotor(int direction, int position) {
    Serial.print("Moving motor ");
    if (direction == FORWARD) {
        Serial.print("FORWARD ");
    } else if (direction == REVERSE) {
        Serial.print("REVERSE ");
    }
    Serial.print("to position ");
    Serial.println(position);

    control_motor(direction);
    delay(getDelay(position));
    control_motor(STOP);

    // Ensure Firebase state is updated to "0" after operation completes
    if (direction == FORWARD) {
        for (int i = 0; i < NUM_POSITIONS; ++i) {
            if (positions[i] == position) {
                update_button_state(positions[i], "0", "0");
                break;
            }
        }
    } else if (direction == REVERSE) {
        for (int i = 0; i < NUM_POSITIONS; ++i) {
            if (positions[i] == position) {
                update_button_state(positions[i], "0", "0");
                break;
            }
        }
    }
}

int getDelay(int position) {
    for (int i = 0; i < NUM_POSITIONS; ++i) {
        if (positions[i] == position) {
            return delays[i];
        }
    }
    return 0; // Default to no delay if position is not found
}

void control_motor(int direction) {
    switch (direction) {
        case STOP:
            Serial.println("Motor Stop");
            digitalWrite(EN1, LOW);
            digitalWrite(IN1, LOW);
            digitalWrite(IN2, LOW);
            break;
        case FORWARD:
            Serial.println("Motor Forward");
            digitalWrite(EN1, HIGH);
            digitalWrite(IN1, HIGH);
            digitalWrite(IN2, LOW);
            break;
        case REVERSE:
            Serial.println("Motor Reverse");
            digitalWrite(EN1, HIGH);
            digitalWrite(IN1, LOW);
            digitalWrite(IN2, HIGH);
            break;
    }
}

// Function to update button states in Firebase for the given position
void update_button_state(int position, String forward_state, String reverse_state) {
    Firebase.setString("/DEVICE_CONTROL/FORWARD_STATUS/" + String(position) + "cm_F", forward_state);
    Firebase.setString("/DEVICE_CONTROL/REVERSE_STATUS/" + String(position) + "cm_R", reverse_state);
}

// Function to handle the root page display
void handleRoot() {
    String htmlPage = "<html><body><h1>WiFi Credentials</h1><form action=\"/submit\" method=\"post\">SSID: <input type=\"text\" name=\"ssid\"><br>Password: <input type=\"password\" name=\"password\"><br><input type=\"submit\" value=\"Submit\"></form></body></html>";
    server.send(200, "text/html", htmlPage);
}

// Function to handle Wi-Fi credential submission
void handleSubmit() {
    if (server.hasArg("ssid") && server.hasArg("password")) {
        ssid = server.arg("ssid");
        password = server.arg("password");

        Serial.println("Received SSID: " + ssid);
        Serial.println("Received Password: " + password);

        // Save credentials to EEPROM
        saveWiFiCredentials(ssid, password);

        // Respond to client and restart
        server.send(200, "text/html", "<html><body><h1>Credentials Saved! Restarting...</h1></body></html>");
        delay(2000); // Delay to allow the response to be sent
        ESP.restart();
    } else {
        server.send(400, "text/html", "<html><body><h1>Invalid Request</h1></body></html>");
    }
}

// Function to save Wi-Fi credentials to EEPROM
void saveWiFiCredentials(const String &ssid, const String &password) {
    int ssidLength = ssid.length();
    int passwordLength = password.length();

    EEPROM.write(0, ssidLength);
    for (int i = 0; i < ssidLength; ++i) {
        EEPROM.write(1 + i, ssid[i]);
    }

    EEPROM.write(1 + ssidLength, passwordLength);
    for (int i = 0; i < passwordLength; ++i) {
        EEPROM.write(2 + ssidLength + i, password[i]);
    }

    EEPROM.commit();
    Serial.println("WiFi credentials saved to EEPROM");
}

// Function to load Wi-Fi credentials from EEPROM
bool loadWiFiCredentials(String &ssid, String &password) {
    int ssidLength = EEPROM.read(0);
    if (ssidLength == 255 || ssidLength == 0) return false;

    ssid = "";
    for (int i = 0; i < ssidLength; ++i) {
        ssid += char(EEPROM.read(1 + i));
    }

    int passwordLength = EEPROM.read(1 + ssidLength);
    if (passwordLength == 255 || passwordLength == 0) return false;

    password = "";
    for (int i = 0; i < passwordLength; ++i) {
        password += char(EEPROM.read(2 + ssidLength + i));
    }

    return true;
}

void setup() {
    Serial.begin(115200);

    // Initialize motor pins
    pinMode(EN1, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    control_motor(STOP); // Ensure motor is off initially

    // Initialize EEPROM
    EEPROM.begin(512);

    // Try to load Wi-Fi credentials
    if (loadWiFiCredentials(ssid, password)) {
        Serial.println("Loaded WiFi credentials:");
        Serial.println("SSID: " + ssid);
        Serial.println("Password: " + password);

        WiFi.begin(ssid.c_str(), password.c_str());
        Serial.print("Connecting to WiFi");
        unsigned long startAttemptTime = millis();

        // Attempt to connect to WiFi for 10 seconds
        while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
            Serial.print(".");
            delay(500);
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.println();
            Serial.println("WiFi connected");
            Serial.print("IP address: ");
            Serial.println(WiFi.localIP());

            // Initialize Firebase
            Firebase.begin(FIREBASE_HOST, FIREBASE_AUTH);
            Serial.println("Firebase initialized");

            // Start Firebase stream for DEVICE_CONTROL path
            Firebase.stream("/DEVICE_CONTROL", handleFirebaseStream);
            Serial.println("Firebase Streaming Started");
        } else {
            Serial.println();
            Serial.println("Failed to connect to WiFi. Starting Access Point mode.");
            WiFi.softAP("ESP32_Config", "12345678");
            IPAddress IP = WiFi.softAPIP();
            Serial.print("AP IP address: ");
            Serial.println(IP);
            
            // Start web server
            server.on("/", handleRoot);
            server.on("/submit", handleSubmit);
            server.begin();
            Serial.println("Web server started");
        }
    } else {
        Serial.println("No WiFi credentials found. Starting Access Point mode.");
        WiFi.softAP("ESP32_Config", "12345678");
        IPAddress IP = WiFi.softAPIP();
        Serial.print("AP IP address: ");
        Serial.println(IP);

        // Start web server
        server.on("/", handleRoot);
        server.on("/submit", handleSubmit);
        server.begin();
        Serial.println("Web server started");
    }
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        //Firebase.loop();
        if (Firebase.failed()) {
            Serial.print("Error !, Firebase stream fail: ");
            Serial.println(Firebase.error());
            delay(1000); // Optional: Adjust delay as needed
        }
    } else {
        server.handleClient();
    }
}
