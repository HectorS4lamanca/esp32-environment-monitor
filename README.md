# ESP32 Environment Monitor

An ESP32 project that reads temperature, humidity, light and touch, and shows the readings on a small OLED screen. Touch the sensor pad to switch pages.

Sensor-Based / Embedded Systems practical · Universiti Utara Malaysia

## Hardware

| Part | Pin |
|---|---|
| ESP32-WROOM-32 | – |
| DHT11 temperature and humidity sensor | GPIO 4 |
| LDR light sensor (digital output) | GPIO 34 |
| Capacitive touch (bare wire tip) | GPIO 27 |
| SSD1306 OLED, I2C (128×64 or 128×32) | SDA 21, SCL 22 |

## Features

- Page 1: temperature (°C) and humidity (%)
- Page 2: light level and touch state
- Touch to change page, with debouncing and thresholds set from a startup baseline reading
- Finds the OLED at address 0x3C or 0x3D automatically
- Prints readings to the Serial Monitor (115200 baud)
- Handles missing sensor readings without crashing

## Run it yourself

1. Install the ESP32 board package in Arduino IDE.
2. Install these libraries: **DHT sensor library**, **Adafruit SSD1306** and **Adafruit GFX**.
3. Open `assignment2sensor.ino`, select your ESP32 board and upload.
