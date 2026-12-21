# ESP32 Intelligent Rural Lighting System

An automatic, motion-aware lighting system designed to provide safer and more energy-efficient lighting for rural homes, lanes, farm paths, and community spaces.

This project was developed for the **Inter College Level Fusion Hackathon**.

## Project Overview

The system uses an ESP32, an LDR sensor, and a PIR motion sensor to control a 12V LED strip automatically.

- **Daytime:** The LED remains OFF.
- **Night + no movement:** The LED glows at 30% brightness.
- **Night + movement:** The LED switches to 100% brightness.
- **Wi-Fi dashboard:** A phone or laptop can access a browser dashboard and select ON, OFF, or AUTO mode.

The ESP32 creates its own Wi-Fi access point, so an internet connection is not required for the local dashboard.

## Components

| Component | Purpose |
|---|---|
| ESP32 DevKit V1 | Main controller and Wi-Fi dashboard host |
| PIR sensor (HC-SR501) | Detects human movement |
| LDR sensor | Detects ambient light / darkness |
| 10 kΩ resistor | Forms the LDR voltage divider |
| Logic-level N-channel MOSFET module | Switches and dims the LED strip using PWM |
| 12V LED strip | Lighting output |
| 12V DC power supply | Supplies power to the LED strip |
| 12V-to-5V buck converter | Steps 12V down to 5V for the ESP32 |
| Breadboard and jumper wires | Circuit assembly |
| 100 Ω resistor | MOSFET gate protection |
| 10 kΩ resistor | MOSFET gate pull-down |

## Repository Contents

```text
ESP32-Intelligent-Rural-Lighting-System/
├── Intelligent_Rural_Lighting_System.ino
├── README.md
└── Block_Diagram.png
```

Add the `.ino` source file and block diagram image to the repository using **Add file → Upload files**.

## Pin Connections Used in the Arduino Sketch

| Module / Signal | ESP32 connection |
|---|---|
| PIR OUT | GPIO 27 |
| LDR voltage-divider output | GPIO 34 (ADC) |
| MOSFET gate control | GPIO 25 |
| Sensor and controller ground | Common GND |

### LDR voltage-divider arrangement

The sketch assumes this divider arrangement:

```text
3.3V
  |
 LDR
  |
  +------ GPIO 34
  |
 10 kΩ resistor
  |
 GND
```

With this arrangement, the ADC reading generally decreases in darkness. The `DARK_THRESHOLD` value in the sketch may need adjustment for the actual LDR and surrounding light conditions.

## Power and LED Driver Notes

- Use the 12V supply for the 12V LED strip and its MOSFET load circuit.
- Use a suitable 12V-to-5V buck converter to supply the ESP32 through its 5V/VIN input, following the board manufacturer's guidance.
- The MOSFET must be suitable for logic-level control from the ESP32.
- The 12V supply ground, MOSFET source ground, and ESP32 ground must be connected together.
- Do **not** connect the 12V supply directly to an ESP32 GPIO or 3.3V pin.
- Check the polarity and current rating of the power supply, LED strip, and buck converter before powering the circuit.

## Arduino IDE Setup

1. Install the Arduino IDE.
2. Add ESP32 board support using the Boards Manager if it is not already installed.
3. Connect the ESP32 DevKit V1 to the computer using a USB data cable.
4. Open `Intelligent_Rural_Lighting_System.ino`.
5. Select the appropriate ESP32 board and COM port.
6. Verify the pin connections and LDR threshold for your circuit.
7. Click **Upload**.
8. Open Serial Monitor at **115200 baud** to view sensor readings and system status.

The sketch uses the built-in `WiFi.h` and `WebServer.h` libraries provided by the ESP32 Arduino board package.

## Using the Wi-Fi Dashboard

1. Power on the ESP32.
2. On a phone or laptop, connect to the Wi-Fi network:
   - **Network name:** `RuralLight-ESP32`
   - **Password:** `RuralLight123`
3. Open a browser and visit: `http://192.168.4.1`
4. Select one of the available modes:

| Mode | Behaviour |
|---|---|
| AUTO | Uses the LDR and PIR readings |
| ON | Sets the LED output to 100% |
| OFF | Turns the LED output OFF |

The dashboard displays the selected mode, light condition, motion status, and brightness.

**Security note:** Change the example access-point password before using the system beyond a demonstration.

## Automatic Lighting Logic

```text
                 Read LDR and PIR
                        |
                 Is it daytime?
                   /        \
                YES          NO
                 |            |
              LED OFF     Is motion detected?
                            /       \
                          YES       NO
                           |         |
                      LED 100%    LED 30%
```

## Adjusting the LDR Threshold

The sketch contains:

```cpp
const int DARK_THRESHOLD = 1800;
```

This is a starting value, not a universal calibration value. Open the Serial Monitor and observe the LDR readings in daylight and darkness. Adjust the threshold to suit the sensor, resistor arrangement, and installation. The sketch also uses a small hysteresis margin to help prevent rapid switching near the threshold.

## Future Enhancements

Possible future additions identified for the project include:

- Solar-powered lighting poles
- Compatible rechargeable battery
- OLED display
- INA219 current sensor
- Multiple lights connected as a smart village network
- Usage data and fault alerts

These are proposed enhancements and are not required by the current Arduino sketch.

## Project Conclusion

The ESP32 Intelligent Rural Lighting System aims to provide safer, reliable, and energy-saving lighting using low-cost components and a simple browser dashboard. Its automatic brightness control helps provide light when needed while reducing unnecessary energy use.

---

**Project:** ESP32 Intelligent Rural Lighting System  
**Event:** Inter College Level Fusion Hackathon
