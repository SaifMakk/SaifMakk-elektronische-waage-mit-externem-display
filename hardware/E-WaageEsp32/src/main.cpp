/* Projektname :E-Waage
 * Institute:FH-Dortmund
 * Module :Technische Anwendungen Seminar
 * Students: Makhlouf Seifeddine , Mohamed Younes Mahdhbi , Ayyoub EL AMRI
 */

#include <Arduino.h>
#include <WiFi.h>
#include <FirebaseESP32.h>
#include <HX711.h>  // Alternative HX711 Library
#include "waagedisplay.h"
#include "DHTesp.h"
#include <WebServer.h>
#include <Preferences.h>

// Define constants
#define DHT_PIN 13
#define HX711_DOUT 4
#define HX711_SCK 5

// WiFi credentials (default)
const char *defaultSSID = "TP-Link_E526";
const char *defaultPassword = "88217604";

// Access Point Credentials
const char *apSSID = "E-Waage";
const char *apPassword = "12345678";

// Firebase credentials
const char *firebaseHost = "https://waage-46348-default-rtdb.firebaseio.com/";
const char *firebaseAuth = "7XJ0YRY3md82e2f8fK2xYD4wzDlTSSa8Ho8doWah";

// Global variables
FirebaseData firebaseData;
FirebaseConfig firebaseConfig;
FirebaseAuth firebaseAuthObj;
DHTesp dhtSensor;
HX711 scale;
WebServer server(80);
Preferences preferences;

// Units
String Unit = "c";
float faktor = 1.0;

// Sensor readings
float humidity = 0.0;
float gewicht = 0.0;
float temperature = 0.0;

// Timing variables
unsigned long lastWeightUpdate = 0;
unsigned long lastWifiCheck = 0;
unsigned long lastSensorRead = 0;
unsigned long lastFirebaseUpdate = 0;
unsigned long lastDisplayUpdate = 0;

const unsigned long weightUpdateInterval = 200;  // Update weight every 200ms
const unsigned long wifiCheckInterval = 10000;   // Check WiFi every 10 seconds
const unsigned long sensorReadInterval = 200;    // Read sensors every 500ms
const unsigned long firebaseUpdateInterval = 500; // Update Firebase every 1 second
const unsigned long displayUpdateInterval = 500;  // Update display every 500ms

// Function prototypes
void setupWiFi();
void setupFirebase();
void setupSensors();
void readSensors();
void readWeight();
void updateDisplay();
void updateFirebase();
void handleResetSignal();
void handleUnitChange();
void refreshOffset();
void ensureWifiConnection();
void printMemoryUsage();
void handleRoot();
void handleSave();
void connectToWiFi();
void waitForCredentials();

void setup() {
    Serial.begin(115200);

    // Initialize preferences for storing SSID and password
    preferences.begin("wifi", false);

    // Check if credentials are stored in flash memory
    String ssid = preferences.getString("ssid", "");
    String password = preferences.getString("password", "");

    if (ssid.length() > 0 && password.length() > 0) {
        Serial.print("Attempting to connect to stored WiFi network: ");
        Serial.print(ssid);
        WiFi.begin(ssid.c_str(), password.c_str());
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500);
            attempts++;
            Serial.print(".");
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("Connected to stored network!");
            Serial.print("IP Address: ");
            Serial.println(WiFi.localIP());
            setupFirebase();
            setupSensors();
            // Enter loop after successful connection
            return;
        } else {
            Serial.println("Failed to connect to stored network.");
        }
    }

    // Set up Access Point if no valid credentials found or failed to connect
    WiFi.softAP(apSSID, apPassword);
    Serial.println("Access Point started");
    Serial.print("IP Address: ");
    Serial.println(WiFi.softAPIP());

    // Define web server routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/save", HTTP_POST, handleSave);

    // Start the web server
    server.begin();

    // Wait for valid credentials
    waitForCredentials();

    // After valid credentials are received and used, the device will be connected to the WiFi
    // and can proceed to the loop()
}

void loop() {
    // Only enter the loop if connected to WiFi
    if (WiFi.status() == WL_CONNECTED) {
        unsigned long currentMillis = millis();

        // Check WiFi connection
        if (currentMillis - lastWifiCheck >= wifiCheckInterval) {
            ensureWifiConnection();
            lastWifiCheck = currentMillis;
        }
        
        // Read sensors
        if (currentMillis - lastSensorRead >= sensorReadInterval) {
            readSensors();
            lastSensorRead = currentMillis;
        }
        
        // Update weight
        if (currentMillis - lastWeightUpdate >= weightUpdateInterval) {
            readWeight();
            lastWeightUpdate = currentMillis;
        }

        // Update display
        if (currentMillis - lastDisplayUpdate >= displayUpdateInterval) {
            updateDisplay();
            lastDisplayUpdate = currentMillis;
        }
        
        // Update Firebase
        if (currentMillis - lastFirebaseUpdate >= firebaseUpdateInterval) {
            updateFirebase();
            lastFirebaseUpdate = currentMillis;
        }
        
        server.handleClient();
        handleResetSignal();
        handleUnitChange();
        printMemoryUsage();
    }
}

void waitForCredentials() {
    while (true) {
        server.handleClient();
        // Check if WiFi is connected after receiving credentials
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("Connected to WiFi. Proceeding...");
            setupFirebase();
            setupSensors();
            break;
        }
        delay(100); // Avoid busy-waiting
    }
}

void setupWiFi() {
    Serial.print("Connecting to WiFi");
    WiFi.begin(defaultSSID, defaultPassword);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(300); // Delay acceptable during setup
        Serial.print(".");
        attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connected to WiFi");
    } else {
        Serial.println("Failed to connect to WiFi");
    }
}

void setupFirebase() {
    firebaseConfig.host = firebaseHost;
    firebaseConfig.signer.tokens.legacy_token = firebaseAuth;
    Firebase.begin(&firebaseConfig, &firebaseAuthObj);
    Firebase.reconnectWiFi(true);
    Serial.println("Connected to Firebase");
}

void setupSensors() {
    dhtSensor.setup(DHT_PIN, DHTesp::DHT22);
    scale.begin(HX711_DOUT, HX711_SCK);
    scale.set_scale(-426.49); // Set calibration factor
    scale.tare(); // Reset the scale to 0
    waagedisplayinit(10);
}

void readSensors() {
    TempAndHumidity data = dhtSensor.getTempAndHumidity();
    temperature = data.temperature;
    humidity = data.humidity;
}

void readWeight() {
    if (scale.is_ready()) {
        gewicht = scale.get_units();
        gewicht = max(gewicht, 0.0f); // Ensure weight is not negative
        Serial.print("Weight: ");
        Serial.println(gewicht);
    } else {
        Serial.println("Scale not ready");
    }
}

void updateDisplay() {
    waagedisplayanzeige(faktor*gewicht, temperature, humidity, Unit.substring(0, 4));
}

void updateFirebase() {
    if (Firebase.setFloat(firebaseData, "/sensor/temperature", temperature)) {
        Serial.println("Temperature updated successfully");
    } else {
        Serial.print("Failed to update temperature: ");
        Serial.println(firebaseData.errorReason());
    }

    if (Firebase.setFloat(firebaseData, "/sensor/humidity", humidity)) {
        Serial.println("Humidity updated successfully");
    } else {
        Serial.print("Failed to update humidity: ");
        Serial.println(firebaseData.errorReason());
    }

    if (Firebase.setFloat(firebaseData, "/sensor/gewicht", faktor*gewicht)) {
        Serial.println("Weight updated successfully");
    } else {
        Serial.print("Failed to update weight: ");
        Serial.println(firebaseData.errorReason());
    }
}

void handleResetSignal() {
    if (Firebase.getBool(firebaseData, "/reset/offset")) {
        if (firebaseData.boolData()) {
           Serial.println("Offset reset requested");
            refreshOffset();
            Firebase.setBool(firebaseData, "/reset/offset", false);
        }
    }
}

void handleUnitChange() {
    if (Firebase.getString(firebaseData, "/unit/selectedUnit")) {
        String newUnit = firebaseData.stringData();
        
        // Check if the unit has changed
        if (newUnit != Unit) {
            Unit = newUnit;
            Serial.println("Unit changed to: " + Unit);

            // Handle different units
            if (Unit == "ml Milch") {
                faktor = 1.03;
                Serial.println("Handling unit: ml Milch");
            } else if (Unit == "ml Wasser") {
                faktor = 1.0;
                Serial.println("Handling unit: ml Wasser");
            } else if (Unit == "g") {
                faktor = 1.0;
                Serial.println("Handling unit: g");
            } else {
                faktor = 1.0;
                Serial.println("Unknown unit: " + Unit);
            }
        }
    }
}

void refreshOffset() {
    Serial.println("Calculating tare offset value...");
    scale.tare(); // Reset tare
    long newOffset = scale.get_offset();
    scale.set_offset(newOffset);
    Serial.print("New tare offset value: ");
    Serial.println(newOffset);
}

void ensureWifiConnection() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.print("Reconnecting to WiFi");
        WiFi.begin(defaultSSID, defaultPassword);
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 20) {
            delay(500); // Delay acceptable during reconnection
            Serial.print(".");
            attempts++;
        }
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("WiFi reconnected");
        } else {
            Serial.println("Failed to reconnect to WiFi. Clearing stored credentials...");
            preferences.remove("ssid");
            preferences.remove("password");
        }
    }
}

void printMemoryUsage() {
    Serial.print("Free heap: ");
    Serial.println(ESP.getFreeHeap());
    Serial.print("Free PSRAM: ");
    Serial.println(ESP.getFreePsram());
}

void handleRoot() {
    // Base64 encoded string for the logo (to be filled in)
    String base64Logo = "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";

    String html = "<html><head><style>";
    html += "body { font-family: Arial, sans-serif; background-color: #f0f0f0; text-align: center; padding: 50px; }";
    html += "h1 { color: #333; }";
    html += "form { background: #fff; padding: 20px; border-radius: 10px; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); display: inline-block; }";
    html += "input[type='text'], input[type='password'] { width: 200px; padding: 10px; margin: 10px 0; border: 1px solid #ccc; border-radius: 5px; }";
    html += "input[type='submit'] { background-color: #4CAF50; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; }";
    html += "input[type='submit']:hover { background-color: #45a049; }";
    html += "</style></head>";
    html += "<body><h1>Willkommen bei E-WAAGE</h1>";
    html += "<img src=\"data:image/png;base64," + base64Logo + "\" alt=\"FH Dortmund Logo\" style=\"width:200px;height:auto;\">";
    html += "<p>Bitte geben Sie Ihre WLAN-Einstellungen ein:</p>";
    html += "<form action=\"/save\" method=\"POST\">";
    html += "SSID: <input type=\"text\" name=\"ssid\" placeholder=\"Ihr WLAN-Name\"><br>";
    html += "Passwort: <input type=\"password\" name=\"password\" placeholder=\"Ihr WLAN-Passwort\"><br>";
    html += "<input type=\"submit\" value=\"Speichern\">";
    html += "</form></body></html>";

    server.send(200, "text/html", html);
}


void handleSave() {
    String ssid = server.arg("ssid");
    String password = server.arg("password");

    if (ssid.length() > 0 && password.length() > 0) {
        preferences.putString("ssid", ssid);
        preferences.putString("password", password);
        server.send(200, "text/html", "Configuration saved. Rebooting...");
        delay(1000);

        // Disconnect from the Access Point and connect to the new WiFi network
        WiFi.softAPdisconnect(true);
        connectToWiFi();

        // Restart the ESP32
        ESP.restart();
    } else {
        server.send(400, "text/html", "SSID and Password cannot be empty.");
    }
}

void connectToWiFi() {
    String ssid = preferences.getString("ssid");
    String password = preferences.getString("password");

    WiFi.begin(ssid.c_str(), password.c_str());

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        attempts++;
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connected to new network!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        setupFirebase();
        setupSensors();
    } else {
        Serial.println("Failed to connect to the new network. Clearing stored credentials...");
        preferences.remove("ssid");
        preferences.remove("password");
    }
}



