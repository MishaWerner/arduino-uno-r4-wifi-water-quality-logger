// Hydroponics Monitoring System with Data Logger
// By Misha Werner
// Monitors Temperature, TDS and pH. Logs data in log.csv
// Logs data at 12:00 o'clock and at start up
// Uses web interface to display data and refreshes each 5 seconds
// Data log can be viewed and downloaded through the web interface

#include <SPI.h>               // SPI bus for SD card
#include <SD.h>                // SD card file operations
#include <WiFiS3.h>            // Wi-Fi and HTTP server on Uno R4 WiFi
#include <RTC.h>               // Built-in RTC on Uno R4 WiFi
#include <NTPClient.h>         // NTP client
#include <WiFiUdp.h>           // UDP socket for NTP
#include <OneWire.h>           // 1-Wire bus for DS18B20
#include <DallasTemperature.h> // DS18B20 temperature library

const int CS_PIN = 10;               // SD card CS pin (SPI)
const int SENSOR_PIN = 7;            // DS18B20 data pin (4.7k pull-up to 5V)
const int TDS_PIN = A0;              // TDS analog pin
const int PH_PIN = A1;               // pH analog pin
const int PH_SAMPLES = 10;           // pH samples to average
const float ADC_RESOLUTION = 1024.0; // 10-bit ADC (0..1023)

char ssid[] = "************";      // Wi-Fi SSID
char pass[] = "****************";  // Wi-Fi password

IPAddress localIP(192, 168, ***, ***); // Static IP
IPAddress gateway(192, 168, ***, ***);   // Gateway
IPAddress subnet(255, 255, 255, 0);  // Subnet mask
IPAddress dns(192, 168, ***,***);      // DNS server

WiFiServer server(80);                            // HTTP server on port 80
WiFiUDP ntpUDP;                                   // UDP socket for NTP
NTPClient ntp(ntpUDP, "pool.ntp.org", 3600, 60000); // +1h offset, 60s interval
OneWire oneWire(SENSOR_PIN);                      // 1-Wire bus on pin 7
DallasTemperature tempSensor(&oneWire);           // DS18B20 instance

bool loggedAtNoonToday = false; // Tracks daily 12:00:00 log

void getDateTimeStrings(String &dateOut, String &timeOut) {
  RTCTime now;      // Current RTC time
  RTC.getTime(now); // Read RTC

  char dBuf[12]; // DD-MM-YYYY
  char tBuf[10]; // HH:MM:SS

  snprintf(dBuf, sizeof(dBuf), "%02d-%02d-%04d", now.getDayOfMonth(), Month2int(now.getMonth()), now.getYear());
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d:%02d", now.getHour(), now.getMinutes(), now.getSeconds());

  dateOut = String(dBuf);
  timeOut = String(tBuf);
}

String getFormattedTimestamp() {
  String d, t;
  getDateTimeStrings(d, t);
  return d + " " + t;
}

float readTemperatureC() {
  tempSensor.requestTemperatures();     // Start conversion
  return tempSensor.getTempCByIndex(0); // Read °C
}

float readTds() {
  int raw = analogRead(TDS_PIN);                        // Read A0
  float volts = raw * 5.0 / ADC_RESOLUTION;             // Convert to V
  float tds = (133.42 * volts * volts * volts - 255.86 * volts * volts + 857.39 * volts) * 0.5;
  return (tds < 0.0) ? 0.0 : tds;                       // Clamp at 0 ppm
}

float voltageToPh(float volts) {
  return 7.0 + ((2.5 - volts) / 0.18); // Nominal pH 7.0 at 2.5V
}

float readPh() {
  long sum = 0; // Sum of samples
  for (int i = 0; i < PH_SAMPLES; i++) {
    sum += analogRead(PH_PIN); // Read A1
    delay(10);                 // Short delay between samples
  }
  float avgVolts = (sum / (float)PH_SAMPLES) * (5.0 / ADC_RESOLUTION);
  return voltageToPh(avgVolts);
}

String buildJsonPayload() {
  String dateStr, timeStr;
  getDateTimeStrings(dateStr, timeStr);

  float tempC = readTemperatureC();
  float tempF = tempC * 9.0 / 5.0 + 32.0;
  float tds = readTds();
  float ph = readPh();

  unsigned long uptimeMs = millis();
  unsigned long uptimeSec = uptimeMs / 1000UL;

  String json = "{";
  json += "\"date\":\"" + dateStr + "\",";
  json += "\"time\":\"" + timeStr + "\",";
  json += "\"uptime_s\":" + String(uptimeSec) + ",";
  json += "\"uptime_ms\":" + String(uptimeMs) + ",";
  json += "\"temp_c\":" + String(tempC, 1) + ",";
  json += "\"temp_f\":" + String(tempF, 1) + ",";
  json += "\"tds_ppm\":" + String(tds, 0) + ",";
  json += "\"ph\":" + String(ph, 2);
  json += "}";
  return json;
}

void logMeasurement(bool printToSerial = false) {
  String dateStr, timeStr;
  getDateTimeStrings(dateStr, timeStr);

  float tempC = readTemperatureC(); // Temperature (°C)
  float tds = readTds();            // TDS (ppm)
  float ph = readPh();              // pH

  bool createHeader = !SD.exists("log.csv");  // Check if file exists
  File file = SD.open("log.csv", FILE_WRITE); // Open for append
  if (!file) {
    return;
  }

  if (createHeader || file.size() == 0) {
    file.println("date,time,temp,tds,ph"); // CSV header
  }

  String row = dateStr + "," + timeStr + "," + String(tempC, 1) + "," + String(tds, 0) + "," + String(ph, 2);
  file.println(row); // Write row
  file.close();      // Close file

  if (printToSerial) {
    Serial.println("Logged row: " + row); // Print once at startup
  }
}

void checkDailyNoonLog() {
  RTCTime now;
  RTC.getTime(now);

  int hr = now.getHour();    // 0..23
  int mn = now.getMinutes(); // 0..59
  int sc = now.getSeconds(); // 0..59

  if (hr == 0 && mn == 0 && sc == 0) {
    loggedAtNoonToday = false; // Reset daily flag at midnight
  }

  if (!loggedAtNoonToday && hr == 12 && mn == 0 && sc == 0) {
    logMeasurement(false); // Log at 12:00:00 PM without serial output
    loggedAtNoonToday = true;
  }
}

void handleApiDataRequest(WiFiClient &client) {
  String payload = buildJsonPayload();

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json; charset=utf-8");
  client.println("Cache-Control: no-store");
  client.println("Connection: close");
  client.println();
  client.print(payload);
}

void handleLogRequest(WiFiClient &client, bool download) {
  File file = SD.open("log.csv"); // Open log.csv for reading
  if (!file) {
    client.println("HTTP/1.1 404 Not Found");
    client.println("Content-Type: text/plain; charset=utf-8");
    client.println("Connection: close");
    client.println();
    client.println("log.csv not found on SD card.");
    return;
  }

  client.println("HTTP/1.1 200 OK");
  if (download) {
    client.println("Content-Type: text/csv; charset=utf-8");
    client.println("Content-Disposition: attachment; filename=\"log.csv\"");
  } else {
    client.println("Content-Type: text/plain; charset=utf-8");
  }
  client.println("Connection: close");
  client.println();

  uint8_t buf[256]; // Stream buffer
  while (file.available()) {
    int count = file.read(buf, sizeof(buf));
    if (count > 0) {
      client.write(buf, count);
    }
  }
  file.close();
}

void handleRootRequest(WiFiClient &client) {
  File file = SD.open("index.htm"); // Open index.htm from SD card
  if (!file) {
    client.println("HTTP/1.1 404 Not Found");
    client.println("Content-Type: text/plain; charset=utf-8");
    client.println("Connection: close");
    client.println();
    client.println("index.htm not found on SD card.");
    return;
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Connection: close");
  client.println();

  uint8_t buf[256]; // Stream buffer
  while (file.available()) {
    int count = file.read(buf, sizeof(buf));
    if (count > 0) {
      client.write(buf, count);
    }
  }
  file.close();
}

void setup() {
  Serial.begin(9600);       // Serial Monitor at 9600 baud
  analogReadResolution(10); // 10-bit ADC (0..1023)

  if (!SD.begin(CS_PIN)) {
    while (true) {
      delay(1000);
    }
  }
  Serial.println("SD card ready."); // Startup message 1

  tempSensor.begin(); // Start DS18B20
  RTC.begin();        // Start RTC

  WiFi.config(localIP, dns, gateway, subnet); // Static IP setup

  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    delay(2000);
  }

  server.begin(); // Start HTTP server
  Serial.print("Web server started at http://"); // Startup message 2
  Serial.println(localIP);

  ntp.begin();
  int attempts = 0;
  while (!ntp.update() && attempts < 15) {
    ntp.forceUpdate();
    delay(500);
    attempts++;
  }

  if (ntp.isTimeSet()) {
    RTCTime syncedTime(ntp.getEpochTime());
    RTC.setTime(syncedTime);
    Serial.println("RTC synced via NTP: " + getFormattedTimestamp()); // Startup message 3
  }

  logMeasurement(true); // Startup message 4 ("Logged row: ...") and initial CSV entry
}

void loop() {
  checkDailyNoonLog(); // Daily 12:00:00 log

  WiFiClient client = server.available();
  if (!client) {
    return;
  }

  String requestLine = "";
  bool gotRequestLine = false;
  String headerLine = "";

  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      if (c == '\n') {
        if (!gotRequestLine) {
          requestLine = headerLine;
          gotRequestLine = true;
        }

        if (headerLine.length() == 0) {
          if (requestLine.startsWith("GET /api/data")) {
            handleApiDataRequest(client);
          } else if (requestLine.startsWith("GET /download")) {
            handleLogRequest(client, true);
          } else if (requestLine.startsWith("GET /log")) {
            handleLogRequest(client, false);
          } else {
            handleRootRequest(client);
          }
          break;
        } else {
          headerLine = "";
        }
      } else if (c != '\r') {
        headerLine += c;
      }
    }
  }

  delay(1);
  client.stop();
}