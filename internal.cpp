#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <Adafruit_BMP085.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// --- Network Setup ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* ws_host = "YOUR_NGROK_URL.ngrok-free.app";
const int ws_port = 80;

// --- Hardware Pins ---
const int EJECTION_PIN = 33;
const int chipSelect = 5;

// --- System Objects ---
Adafruit_BMP085 bmp;
Adafruit_MPU6050 mpu;
WebSocketsClient webSocket;

// --- Flight State Variables ---
unsigned long launchCommandTime = 0;
unsigned long liftoffTime = 0;
bool countdownActive = false;
bool isFlying = false;
bool hasEjected = false;

// --- Telemetry Variables ---
float baseAltitude = 0;
float currentAltitude = 0;
float previousAltitude = 0;
unsigned long lastAltTime = 0;
unsigned long lastLogTime = 0;

// --- PLACEHOLDER ---
const int EJECTION_BACKUP_TIME_SEC = 15; // Set your "X amount of seconds" here

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    String msg = (char*)payload;
    if (msg == "LAUNCH" && !countdownActive) {
      countdownActive = true;
      launchCommandTime = millis();
      webSocket.sendTXT("Rocket: Acknowledged Launch. Internal T-20s started.");
    }
  }
}

void setup() {
  Serial.begin(115200);
  
  pinMode(EJECTION_PIN, OUTPUT);
  digitalWrite(EJECTION_PIN, LOW); // Secure pyrotechnics

  // Initialize Sensors
  if (!bmp.begin()) while (1);
  if (!mpu.begin()) while (1);
  mpu.setAccelerometerRange(MPU6050_RANGE_16_G);
  mpu.setGyroRange(MPU6050_RANGE_2000_DEG);

  // Initialize SD
  if (!SD.begin(chipSelect)) while (1);
  File dataFile = SD.open("/flight.txt", FILE_APPEND);
  if (dataFile) {
    dataFile.println("MS,Alt(m),DescentRate(m/s),AccelX,AccelY,AccelZ");
    dataFile.close();
  }

  // Get Base Altitude (Average of 10 readings)
  for(int i=0; i<10; i++) { baseAltitude += bmp.readAltitude(); delay(50); }
  baseAltitude /= 10.0;
  previousAltitude = 0; // Relative to ground

  // Connect Network
  WiFi.begin(ssid, password);
  webSocket.begin(ws_host, ws_port, "/");
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000);
}

void loop() {
  unsigned long currentMillis = millis();

  // Handle WiFi non-blockingly. Will stop processing if signal is lost during flight.
  if (WiFi.status() == WL_CONNECTED) {
    webSocket.loop();
  }

  // 1. TIMING LOGIC (T-0 Sync)
  if (countdownActive && !isFlying) {
    if (currentMillis - launchCommandTime >= 20000) {
      isFlying = true;
      countdownActive = false;
      liftoffTime = currentMillis;
    }
  }

  // 2. FAST LOGGING & SENSOR READ (50Hz / 20ms)
  if (currentMillis - lastLogTime >= 20) {
    lastLogTime = currentMillis;
    
    // Calculate Relative Altitude
    currentAltitude = bmp.readAltitude() - baseAltitude;
    float dt = (currentMillis - lastAltTime) / 1000.0;
    
    // Calculate Descent Rate (Positive value means rocket is falling)
    float descentRate = (previousAltitude - currentAltitude) / dt;
    
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // Write to SD
    String data = String(currentMillis) + "," + String(currentAltitude) + "," + 
                  String(descentRate) + "," + String(a.acceleration.x) + "," + 
                  String(a.acceleration.y) + "," + String(a.acceleration.z);
    
    File dataFile = SD.open("/flight.txt", FILE_APPEND);
    if (dataFile) {
      dataFile.println(data);
      dataFile.close();
    }

    // 3. EJECTION LOGIC (Only runs post T-0)
    if (isFlying && !hasEjected) {
      
      bool condition1 = (descentRate > 2.0); // Falling faster than 2m/s
      bool condition2 = ((currentMillis - liftoffTime) > (EJECTION_BACKUP_TIME_SEC * 1000)) && (currentAltitude > 3.0);
      bool groundAbort = ((currentMillis - liftoffTime) > (EJECTION_BACKUP_TIME_SEC * 1000)) && (currentAltitude <= 3.0);

      if (condition1 || condition2) {
        digitalWrite(EJECTION_PIN, HIGH); // FIRE EJECTION
        hasEjected = true;
        if (WiFi.status() == WL_CONNECTED) {
          webSocket.sendTXT("Rocket: EJECTION CHARGE FIRED!");
        }
        // Keep pin high for 1 second to ensure ignition, then off
        delay(1000); 
        digitalWrite(EJECTION_PIN, LOW);
      } 
      else if (groundAbort) {
        // Prevent looping the abort message, trigger state change
        hasEjected = true; 
        if (WiFi.status() == WL_CONNECTED) {
          webSocket.sendTXT("Rocket: Ejection aborted. Altitude < 3m.");
        }
      }
    }

    // Update for next loop's calculus
    previousAltitude = currentAltitude;
    lastAltTime = currentMillis;
  }
}