# SJS Labs – Smart Refrigerator (IoT)

ESP32-based smart refrigerator prototype with local LCD feedback, sensor monitoring and a browser dashboard.

> Developed under **SJS Labs | Projects & Innovation**. This repository documents a prototype project.

## Features
- Three IR inputs are used for inventory-slot presence tracking.
- DHT11 measures temperature and humidity.
- MQ-2 gas/smoke sensor and flame sensor provide prototype alerts.
- Door contact switch monitors door state.
- LED and buzzer provide local indication.
- 16×2 I2C LCD displays local status.
- ESP32 hosts a Wi-Fi web dashboard; firmware uses Preferences for stored data.

## Hardware / Components
- ESP32 Dev Module
- Three IR sensors
- DHT11
- MQ-2 gas sensor
- Flame sensor
- Door contact / reed switch
- 16×2 I2C LCD (address configured as 0x27)
- LED and buzzer
- Regulated power supply

## Software / Technologies
- Arduino C++
- ESP32 Wi-Fi
- WebServer
- Preferences
- LiquidCrystal_I2C
- DHT sensor library

## Repository contents
See the source folders for firmware and server code. `docs/` contains supplied diagrams or documentation where available.

## Setup
1. Open `src/smart_fridge.ino` in Arduino IDE.
2. Copy `src/secrets.example.h` to `src/secrets.h` and enter your Wi-Fi credentials.
3. Install ESP32 board support and the `DHT` and `LiquidCrystal_I2C` libraries.
4. Compare the GPIO definitions at the top of the sketch with the supplied `docs/circuit-diagram.webp` and your physical wiring.
5. Upload the sketch, open Serial Monitor and use the local dashboard address printed by the ESP32.
6. Refer to `docs/project-documentation.docx` for the project report.

## Safety, security and limitations
Important: confirm the wiring against the firmware pin definitions before powering the circuit. ESP32 GPIO is 3.3V logic and is not 5V tolerant. MQ-2 modules may have analog/digital output voltage levels that require conditioning; do not connect a 5V output directly to an ESP32 pin. Sensor readings are prototype indications, not calibrated food-safety measurements or certified fire/gas alarms.

- Remove or keep private all real credentials, tokens, private network addresses and personal data.
- Verify wiring, voltage levels and actuator behavior before powering the complete prototype.
- This project is an educational / demonstration prototype, not a certified safety system.

## Author
**SJS Labs – Projects & Innovation**
