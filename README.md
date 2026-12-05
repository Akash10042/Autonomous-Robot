# ESP32 Wi-Fi & Autonomous Robot

An ESP32 robot car that supports both manual Wi-Fi control via a web browser and autonomous obstacle avoidance using an ultrasonic sensor, servo motor, and OLED display.

## Features

- **Manual Mode:** Control the robot (`Forward`, `Reverse`, `Left`, `Right`) from a mobile or desktop web browser.
- **Autonomous Mode:** Detects obstacles using an HC-SR04 ultrasonic sensor, scans left and right with a servo motor, and turns toward the clearer path.
- **Built-in Wi-Fi Hotspot:** Runs in Access Point mode, hosting the control interface locally at `192.168.4.1`.
- **OLED Status Display:** Shows current mode, obstacle distance (`cm`), and turn direction on a 128x64 SSD1306 OLED screen.

## Hardware Required

- ESP32 Development Board
- Dual H-Bridge Motor Driver
- DC Gear Motors and Chassis
- HC-SR04 Ultrasonic Sensor
- SG90 Micro Servo Motor
- 0.96" SSD1306 I2C OLED Display (128x64)
- Battery Pack

*(Refer to the attached schematics in this repository for wiring connections.)*

## Libraries Required

Install these via the Arduino IDE Library Manager:
- `ESP32Servo`
- `Adafruit GFX Library`
- `Adafruit SSD1306`

Built-in ESP32 core libraries used:
- `Wire`
- `WiFi`
- `WebServer`

## Setup and Usage

1. Wire the components according to the attached schematics.
2. Open the `.ino` sketch in the Arduino IDE.
3. Set your desired Wi-Fi hotspot name (`ssid`) and password (`password`) in the code.
4. Select **ESP32 Dev Module** and upload the code to your board.
5. Connect your phone or computer to the ESP32 Wi-Fi hotspot using the credentials you set.
6. Open a browser and go to `http://192.168.4.1`.
7. Use the on-screen controls to drive manually or switch to autonomous mode.

## Web Endpoints

- `/` - Serves the web control interface
- `/move?dir=<direction>` - Moves the robot (`forward`, `reverse`, `left`, `right`)
- `/stop` - Stops all motors and centers the servo
- `/mode?set=<mode>` - Switches between `manual` and `auto` modes
