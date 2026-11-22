#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <MFRC522.h>

// RFID wiring
#define SS_PIN 5
#define RST_PIN 22

MFRC522 rfid(SS_PIN, RST_PIN);

// Wi-Fi details
const char* ssid = "CLASSROOM_STATION";
const char* password = "classroom123";

// Web server
WebServer server(80);

// RFID event information
String lastUID = "";
unsigned long lastDetectedAt = 0;
unsigned long eventId = 0;
unsigned long lastReadAt = 0;

const unsigned long EVENT_WINDOW = 15000;
const unsigned long READ_COOLDOWN = 3000;

// Send RFID status to Android app
void sendStatus() {
  bool detected = (lastDetectedAt != 0 &&
                   millis() - lastDetectedAt < EVENT_WINDOW);

  String response = "{";
  response += "\"mode\":\"classroom\",";
  response += "\"tagDetected\":";
  response += detected ? "true" : "false";
  response += ",";
  response += "\"uid\":\"" + lastUID + "\",";
  response += "\"eventId\":" + String(eventId);
  response += "}";

  server.send(200, "application/json", response);
}

void setup() {
  Serial.begin(115200);

  // Start RFID reader
  SPI.begin(18, 19, 23, 5);
  rfid.PCD_Init();

  Serial.println("RFID Reader Started!");

  // Start Wi-Fi hotspot
  WiFi.softAP(ssid, password);

  Serial.println("Wi-Fi Started!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Start HTTP server
  server.on("/", []() {
    server.send(200, "text/plain",
                "CLASSROOM STATION IS RUNNING");
  });

  server.on("/status", HTTP_GET, sendStatus);

  server.begin();

  Serial.println("HTTP Server Started!");
  Serial.println("Waiting for RFID tag...");
}

void loop() {
  // Keep Wi-Fi server running
  server.handleClient();

  // Check for RFID card
  if (millis() - lastReadAt >= READ_COOLDOWN) {

    if (rfid.PICC_IsNewCardPresent() &&
        rfid.PICC_ReadCardSerial()) {

      lastUID = "";

      for (byte i = 0; i < rfid.uid.size; i++) {
        if (rfid.uid.uidByte[i] < 0x10) {
          lastUID += "0";
        }

        lastUID += String(rfid.uid.uidByte[i], HEX);
      }

      lastUID.toUpperCase();

      lastDetectedAt = millis();
      eventId++;
      lastReadAt = millis();

      Serial.println("--------------------");
      Serial.println("RFID TAG DETECTED!");
      Serial.print("UID: ");
      Serial.println(lastUID);
      Serial.println("CLASSROOM MODE SIGNAL SENT");
      Serial.println("--------------------");

      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();
    }
  }
}