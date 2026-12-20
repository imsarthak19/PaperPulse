#include <SoftwareSerial.h>

// NodeMCU Pin Definitions
// D5 (GPIO14) = ESP RX (unused for now)
// D6 (GPIO12) = ESP TX -> Connect to Printer RX
#define PRINTER_RX D5
#define PRINTER_TX D6

SoftwareSerial printer(PRINTER_RX, PRINTER_TX);

// Basic ESC/POS Commands
void printerInit() {
  printer.write(0x1B); // ESC
  printer.write(0x40); // @ (Initialize printer)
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

void setup() {
  // Serial Monitor for MacBook debugging
  Serial.begin(115200);
  delay(500);
  Serial.println("\n--- PaperPulse Booting ---");

  // Thermal Printer Serial (9600 baud from Phase 1)
  printer.begin(9600);
  delay(500);

  Serial.println("Sending test print to thermal printer...");

  printerInit();

  // Header
  setAlign(1); // Center
  setBold(true);
  printer.println("PAPERPULSE");
  setBold(false);
  printer.println("Say it. Print it.");
  printer.println("--------------------------------");

  // Body
  setAlign(0); // Left
  printer.println("Status: ESP8266 Connected");
  printer.println("Baud:   9600");
  printer.println("Phase:  2 (Hardware Test)");
  printer.println("--------------------------------");

  // Feed paper so you can tear it cleanly
  printer.println("\n\n\n");

  Serial.println("Print job sent!");
}

void loop() {
  // Nothing here yet—press the RST button on the NodeMCU to print again
}