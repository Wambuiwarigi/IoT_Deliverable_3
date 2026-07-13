# Sensor Data Transmission and Visualisation on Cloud Platforms

ESP32-S + MQ-5 + DHT22 + LCD → InfluxDB → Grafana

This project implements an IoT device that reads gas concentration and temperature/humidity data, displays live readings locally on an LCD, and transmits the data to a cloud time-series database (InfluxDB) for visualisation on a Grafana dashboard.

---

## Project Contents

| File | Purpose |
|---|---|
| `sensor_dashboard.ino` | ESP32 firmware: Reads the sensors, drives the LCD, and writes each reading to InfluxDB over HTTPS |
| `diagram.json` | Wokwi wiring diagram: how the ESP32, DHT22, gas sensor, and I2C LCD are connected |
| `libraries.txt` | Arduino library dependencies, auto-installed by Wokwi's Library Manager on build |

---

## Device Architecture (`diagram.json`)

| Component | Interface | ESP32 GPIO |
|---|---|---|
| DHT22 (temperature + humidity) | Digital, single-wire | GPIO 4 |
| MQ-5 (gas sensor) | Analogue | GPIO 34 (ADC1) |
| 16x2 LCD (I2C backpack) | I2C | SDA → GPIO 21, SCL → GPIO 22 |

> Wokwi's parts library has no MQ-5 model specifically, so `diagram.json` uses the MQ-2 gas-sensor part as a functional analogue stand-in, both expose the same analogue interface.

---

## Firmware Logic (`sensor_dashboard.ino`)

The sketch runs a continuous loop that:

1. **Reads sensors**: DHT22 temperature/humidity via the `DHT` library, and MQ-5 gas concentration via `analogRead()` converted to an estimated ppm value using a Rs/R0 curve-fit.
2. **Displays locally**: Updates the I2C LCD each cycle with current temperature, humidity, and gas ppm.
3. **Transmits to the cloud** Every 10 seconds, connects to InfluxDB over HTTPS (`WiFiClientSecure`) and writes the reading as a single InfluxDB line-protocol point:
   ```
   sensor_data,device=esp32_lab temperature=<t>,humidity=<h>,gas_ppm=<g>
   ```
   Authentication uses a bearer API token (`Authorization: Token <token>` header), and the org/bucket names are URL-encoded before being placed in the request.

This is how the "communication logic to InfluxDB and Grafana" requirement is achieved: InfluxDB receives and stores each point as time-series data (via the `/api/v2/write` endpoint), and Grafana then queries that same bucket with Flux to render the dashboard visualisations.

---

## Library Manager Dependencies (`libraries.txt`)

Wokwi reads this file and installs the listed libraries automatically before building:

- **DHT sensor library**: Driver for the DHT22
- **Adafruit Unified Sensor**: Required dependency of the DHT library
- **LiquidCrystal I2C**: Driver for the I2C LCD backpack

No manual library installation is needed; opening the project in Wokwi and hitting "Start Simulation" triggers the install.
