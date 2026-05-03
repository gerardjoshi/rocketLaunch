#include <WiFi.h>
#include <WebSocketsClient.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* ws_host = "YOUR_NGROK_URL.ngrok-free.app"; // Strip "ws://" or "http://"
const int ws_port = 80; // Ngrok uses port 80 for HTTP/WS forwarding

const int IGNITION_PIN = 32;

WebSocketsClient webSocket;
unsigned long launchCommandTime = 0;
bool countdownActive = false;
bool ignited = false;

void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_TEXT) {
    String msg = (char*)payload;
    if (msg == "LAUNCH" && !countdownActive && !ignited) {
      countdownActive = true;
      launchCommandTime = millis();
      webSocket.sendTXT("Pad: Launch sequence started. T-20 seconds.");
      Serial.println("Countdown Started!");
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(IGNITION_PIN, OUTPUT);
  digitalWrite(IGNITION_PIN, LOW); // Secure pyrotechnics

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi Connected");

  webSocket.begin(ws_host, ws_port, "/");
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(5000);
}

void loop() {
  webSocket.loop();

  if (countdownActive && !ignited) {
    if (millis() - launchCommandTime >= 20000) {
      digitalWrite(IGNITION_PIN, HIGH); // FIRE ENGINE
      ignited = true;
      countdownActive = false;
      webSocket.sendTXT("Pad: IGNITION FIRED.");
      Serial.println("IGNITION FIRED");
      
      delay(3000); // Hold gate open for 3 seconds
      digitalWrite(IGNITION_PIN, LOW); 
    }
  }
}