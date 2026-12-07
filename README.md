# Arduino Uno R4 WiFi Water Monitoring System & Data Logger

A web server and data logger for the **Arduino Uno R4 WiFi** that reads water quality sensors, syncs time via NTP/RTC, serves a live HTML dashboard from an SD card (`index.htm`), and logs measurements to `log.csv` at boot and daily at `12:00:00` (noon).

![Sensor Station Web Interface](images/Sensordstation.png)

## Update Note
On **07-12-2026**, the web interface was updated with a modern dark UI, live client-side clock ticking, uptime ("Online Since") calculation, and a JSON `/api/data` endpoint for 5-second background sensor updates without full page reloads.

## Features
- **Board:** Arduino Uno R4 WiFi (`WiFiS3` and built-in `RTC`)
- **Sensors:**
  - **DS18B20** temperature sensor on Pin `7` (with `4.7kΩ` pull-up resistor to `5V`)
  - **Analog TDS sensor** on `A0` (ppm)
  - **Analog pH sensor** on `A1` (averaged readings)
- **SD Card Storage:** FAT32 SD card on CS Pin `10` (`index.htm`, `log.csv`)
- **Timekeeping:** NTP time sync into the built-in RTC (`DD-MM-YYYY` and `HH:MM:SS`)
- **Automatic Logging:** Appends `date,time,temp,tds,ph` at startup and once daily at `12:00:00`
- **Web Endpoints:**
  - `/` — Streams `index.htm` from the SD card
  - `/api/data` — Returns live RTC date/time, uptime, and sensor readings as JSON (`no-store`)
  - `/log` — Views `log.csv` inline as plain text
  - `/download` — Downloads `log.csv` as a CSV attachment

## Repository Structure

| Item | Description |
| :--- | :--- |
| `R4_WIFI_Hydro` | Main monitoring system code to upload to the Arduino Uno R4 WiFi |
| `R4_WIFI_MACREQUEST` | Utility sketch to read and display the Arduino Uno R4 WiFi MAC address |
| `SD Card` | Files to place on the SD card (`index.htm`, `log.csv`, `TEST.TXT`) |
| `images` | Screenshots and media used in the documentation (`Sensordstation.png`) |
| `Manual.pdf` | Pre-upload notes, required components, configuration steps, and wiring diagram |
| `LICENSE` | Repository license |
| `.gitignore` | Ignored build, OS, and temporary files |

## Quick Setup
1. Read **`Manual.pdf`** for the full component list, pre-upload notes, and wiring diagram.
2. Copy the files from **`SD Card`** (`index.htm`, `log.csv`, `TEST.TXT`) onto a FAT32-formatted SD card.
3. Open the sketch in **`R4_WIFI_Hydro`**, set your Wi-Fi credentials (`ssid` and `pass`) and static IP settings if needed, and upload to the Arduino Uno R4 WiFi.
4. Use **`R4_WIFI_MACREQUEST`** if you need the board's MAC address (for example for router DHCP reservation).
5. Open the Serial Monitor at **9600 baud** to verify startup messages, then open the web server IP address in your browser[cite: 4].