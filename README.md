# AquaGuard

## Smart Water Monitoring and Consumption Management System

AquaGuard is an ESP32-based project designed to monitor water consumption and water levels.

## Features
- ESP32-based controller
- Local web dashboard
- Arduino IoT Cloud integration
- Water-level monitoring
- Water-flow monitoring
- Total water-consumption tracking

## Hardware
- ESP32 DevKit V1
- YF-S201 water-flow sensor
- HC-SR04 ultrasonic sensor
- OLED display
- Buzzer

## Software
- Arduino IDE / Arduino CLI
- Arduino IoT Cloud
- HTML and CSS

## Setup
1. Install the ESP32 board package.
2. Install the required Arduino libraries.
3. Copy `CombinedProject/arduino_secrets.h.example` to `CombinedProject/arduino_secrets.h`.
4. Enter your own Wi-Fi and Arduino Cloud credentials in the new file.
5. Upload `CombinedProject.ino` to your ESP32.

## Security
Never upload your actual Wi-Fi password or Arduino Cloud device key.

## Project Status
Under development.
