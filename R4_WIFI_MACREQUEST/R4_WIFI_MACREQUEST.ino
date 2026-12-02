#include <WiFiS3.h>

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    ;
  }

  // Controleer of de Wi-Fi-module aanwezig is
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Geen communicatie met de Wi-Fi-module!");
    while (true);
  }

  byte mac[6];
  WiFi.macAddress(mac);

  Serial.print("MAC-adres: ");
  for (int i = 5; i >= 0; i--) {
    if (mac[i] < 16) {
      Serial.print("0");
    }
    Serial.print(mac[i], HEX);
    if (i > 0) {
      Serial.print(":");
    }
  }
  Serial.println();
}

void loop() {
}