#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>

// --- Wi-Fi Credentials (remove before committing to Git) ---
const char* WIFI_SSID = "";
const char* WIFI_PASS = "";

// --- NodeMCU Pin Definitions ---
#define PRINTER_RX D5
#define PRINTER_TX D6

SoftwareSerial printer(PRINTER_RX, PRINTER_TX);
ESP8266WebServer server(80);

unsigned long lastWifiCheck = 0;

// --- ESC/POS Helpers ---
void printerInit() {
  printer.write(0x1B);
  printer.write(0x40);
  delay(50);
}

void setAlign(uint8_t align) {
  printer.write(0x1B);
  printer.write(0x61);
  printer.write(align);
}

void setBold(bool on) {
  printer.write(0x1B);
  printer.write(0x45);
  printer.write(on ? 1 : 0);
}

void printDivider() {
  printer.println("--------------------------------");
}

void printStartupSlip(bool wifiConnected) {
  printerInit();
  setAlign(1);
  setBold(true);
  printer.println("PAPERPULSE API READY");
  setBold(false);
  printDivider();

  setAlign(0);
  if (wifiConnected) {
    printer.print("IP:   ");
    printer.println(WiFi.localIP());
    printer.println("Host: http://paperpulse.local");
  } else {
    printer.println("Wi-Fi: FAILED");
  }
  printDivider();
  printer.println("\n\n\n");
}

// --- API Route Handlers ---
void handleStatus() {
  String json = "{\"status\":\"online\",\"device\":\"PaperPulse\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  server.send(200, "application/json", json);
}

void handlePrintText() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Empty request body\"}");
    return;
  }

  String text = server.arg("plain");
  if (text.length() == 0 || text.length() > 2000) {
    server.send(400, "application/json", "{\"error\":\"Text must be between 1 and 2000 characters\"}");
    return;
  }

  Serial.println("Printing incoming job...");
  printerInit();
  setAlign(0);
  printer.println(text);
  printer.println("\n\n\n");

  server.send(200, "application/json", "{\"status\":\"printed\"}");
}

// --- Wi-Fi Setup ---
bool connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to Wi-Fi");
  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
    if (MDNS.begin("paperpulse")) {
      Serial.println("mDNS started: http://paperpulse.local");
    }
    return true;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  printer.begin(9600);
  delay(500);

  bool connected = connectWiFi();
  printStartupSlip(connected);

  if (connected) {
    server.on("/status", HTTP_GET, handleStatus);
    server.on("/print/text", HTTP_POST, handlePrintText);
    server.begin();
    Serial.println("HTTP Print API started on port 80");
  }
}

void loop() {
  MDNS.update();
  server.handleClient();

  if (millis() - lastWifiCheck >= 30000) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.reconnect();
    }
  }
}