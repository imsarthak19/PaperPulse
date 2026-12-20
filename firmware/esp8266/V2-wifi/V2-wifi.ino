#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <SoftwareSerial.h>

// --- Wi-Fi Credentials (remove before committing to Git) ---
const char* WIFI_SSID = "";
const char* WIFI_PASS = "";

// --- NodeMCU Pin Definitions ---
#define PRINTER_RX D5
#define PRINTER_TX D6

SoftwareSerial printer(PRINTER_RX, PRINTER_TX);

unsigned long lastWifiCheck = 0;

// --- ESC/POS Helpers ---
void printerInit() {
  printer.write(0x1B);
  printer.write(0x40);
  delay(50);
}

void setAlign(uint8_t align) {
  // 0 = Left, 1 = Center, 2 = Right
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
  printer.println("PAPERPULSE");
  setBold(false);
  printer.println("Say it. Print it.");
  printDivider();

  setAlign(0);
  if (wifiConnected) {
    printer.println("Wi-Fi:  CONNECTED");
    printer.print("SSID:   ");
    printer.println(WIFI_SSID);
    printer.print("IP:     ");
    printer.println(WiFi.localIP());
    printer.println("Host:   paperpulse.local");
  } else {
    printer.println("Wi-Fi:  FAILED");
    printer.println("Check SSID/pass (2.4GHz only)");
  }

  printDivider();
  printer.println("\n\n\n");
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
    Serial.print("Connected! IP address: ");
    Serial.println(WiFi.localIP());

    if (MDNS.begin("paperpulse")) {
      Serial.println("mDNS responder started: http://paperpulse.local");
    }
    return true;
  } else {
    Serial.println("Wi-Fi connection failed.");
    return false;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n--- PaperPulse Booting ---");

  printer.begin(9600);
  delay(500);

  bool connected = connectWiFi();
  printStartupSlip(connected);
}

void loop() {
  MDNS.update();

  // Non-blocking Wi-Fi check every 30 seconds
  if (millis() - lastWifiCheck >= 30000) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Wi-Fi lost. Attempting reconnect...");
      WiFi.reconnect();
    }
  }
}