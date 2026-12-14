# Smart Wearable Posture Detection and Correction System

A low-cost, wearable posture monitor built with an **ESP32** and an **MPU6050** accelerometer. It learns your correct sitting posture, then watches your upper-body tilt in real time and warns you with a buzzer and LED when you slouch or bend forward for too long.

## Project Team

| Name | Scholar No. |
| --- | --- |
| Meha Agrawal | 26215011107 |
| Janhvi Singh | 26215011104 |
| Sarvesh Pade | 26215011124 |

**Submitted to:** Dr. Vijay Bhaskar Semwal

> Course project for **Sensors, Microcontroller and Embedded System** (November 2026).

---

## Table of Contents

- [Features](#features)
- [How It Works](#how-it-works)
- [Hardware Required](#hardware-required)
- [Pin Connections](#pin-connections)
- [Software Setup](#software-setup)
- [Usage](#usage)
- [LED and Buzzer Indicators](#led-and-buzzer-indicators)
- [Configuration](#configuration)
- [Sample Serial Output](#sample-serial-output)
- [Limitations and Future Scope](#limitations-and-future-scope)
- [Project Team](#project-team)
- [License](#license)

---

## Features

- **Real-time posture monitoring** at about 10 readings per second.
- **One-button calibration**: your own correct posture becomes the reference, so it works for any user and any sensor mounting.
- **Orientation-independent tilt angle** computed from the 3-axis gravity vector.
- **Delayed alerts**: the alarm triggers only after continuous bad posture for 3 seconds, so brief movements do not cause false alarms.
- **Sensor fault detection**: if the MPU6050 stops responding, the device alerts you and asks for recalibration.
- **Portable and rechargeable**: runs from a Li-ion cell with a TP4056 charging module.
- **Rule-based and lightweight**: no training data or machine learning needed.

## How It Works

1. **Sense**: the ESP32 reads raw acceleration (`ax`, `ay`, `az`) from the MPU6050 over I2C.
2. **Normalize**: values are converted to g units and normalized into a unit gravity vector.
3. **Compare**: the angle between the current vector and the calibrated reference vector is found using the dot product:

   ```
   angle = arccos( current · reference ) × 180 / π
   ```

4. **Decide**: if the angle stays above the threshold (default **15°**) for longer than the alert delay (default **3 s**), the posture is considered poor and the alert starts.
5. **Recover**: when you return to the reference posture, the alert stops automatically.

### Calibration

Press the button while sitting straight and stay still. The ESP32 takes **100 samples** (30 ms apart, about 3 seconds), averages them, and stores the normalized result as the reference vector. Averaging reduces sensor noise and small movements. Calibration is rejected if the sensor cannot be read or the averaged data is invalid.

### State Machine

```
        ┌──────────────┐  button press   ┌───────────────┐
 boot ─►│ Not          │────────────────►│ Calibrating   │
        │ calibrated   │◄────────────────│ (100 samples) │
        └──────────────┘   failed        └───────┬───────┘
               ▲                                 │ success
               │ sensor error                    ▼
               │                         ┌───────────────┐
               └─────────────────────────│ Monitoring    │
                                         └───────────────┘
                 angle ≤ 15°  → GOOD POSTURE
                 angle > 15°, < 3 s → BENDING (waiting)
                 angle > 15°, ≥ 3 s → POOR POSTURE (alert)
```

## Hardware Required

| Component | Purpose |
| --- | --- |
| ESP32 development board | Main controller |
| MPU6050 (GY-521) module | Accelerometer + gyroscope (IMU) |
| Buzzer module (3 V) | Audible alert (2 kHz tone) |
| LED (status) | Visual status indicator (the on-board LED on GPIO 2 can be used) |
| Push button | Calibration trigger |
| Li-ion cell (e.g. 2200 mAh) + TP4056 module | Rechargeable power supply |
| Power switch | On/off control |
| Breadboard + jumper wires | Solder-free assembly |

## Pin Connections

| Device | ESP32 Pin | Notes |
| --- | --- | --- |
| MPU6050 SDA | GPIO 21 | I2C data |
| MPU6050 SCL | GPIO 22 | I2C clock |
| MPU6050 VCC / GND | 3.3 V / GND | Powered at 3.3 V |
| Buzzer signal | GPIO 27 | Plus buzzer GND to GND |
| Calibration button | GPIO 32 | Other side to GND (uses internal pull-up) |
| Status LED | GPIO 2 | On-board LED on most ESP32 boards |

MPU6050 I2C address: `0x68`.

> If you add an external LED, connect it through a 220 Ω resistor to the chosen GPIO and GND.

## Software Setup

### Requirements

- [Arduino IDE](https://www.arduino.cc/en/software) 2.x (or PlatformIO)
- ESP32 board support package by Espressif
- Libraries: `Wire` and `math.h` (both included, no extra installs needed)

### Installing ESP32 board support in Arduino IDE

1. Open **File → Preferences**.
2. Add this URL to *Additional Boards Manager URLs*:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Open **Tools → Board → Boards Manager**, search for **esp32**, and install it.

### Upload the code

1. Clone this repository:
   ```bash
   git clone https://github.com/<your-username>/<your-repo-name>.git
   ```
2. Open the `.ino` sketch in Arduino IDE.
3. Select your board (e.g. **ESP32 Dev Module**) and the correct COM port.
4. Click **Upload**.
5. Open the **Serial Monitor** at **115200 baud**.

## Usage

1. Power on the device and fix it on your upper back or chest, with the sensor firmly mounted.
2. After a short startup beep, the LED **blinks slowly**, meaning it is waiting for calibration.
3. Sit or stand in your **correct posture** and stay still.
4. **Press the calibration button.** The LED blinks quickly during calibration.
5. Two short beeps and a steady LED confirm that calibration succeeded.
6. Monitoring starts. If you slouch past the threshold for 3 seconds, the buzzer and LED alert you.
7. Straighten up and the alert stops. Press the button again at any time to recalibrate.

## LED and Buzzer Indicators

| Situation | LED | Buzzer |
| --- | --- | --- |
| Powered on, not calibrated | Slow blink | Off |
| Calibrating | Fast blink | Off |
| Calibration successful | Solid on | 2 short beeps |
| Good posture | Solid on | Off |
| Bending, under 3 s | Solid on | Off |
| Poor posture (3 s or more) | Blinking (500 ms) | Intermittent beeping |
| Sensor error | Off or unchanged | 3 short beeps, then recalibration needed |
| Calibration failed | Off | Off (message on serial monitor) |

## Configuration

Key parameters are defined at the top of the sketch:

```cpp
#define THRESHOLD   15.0   // Tilt angle (degrees) that counts as bad posture
#define ALERT_DELAY 3000   // Time (ms) of continuous bad posture before alerting
```

Pin assignments (`SDA_PIN`, `SCL_PIN`, `BUZZER`, `BUTTON`, `BLUE_LED`) can also be changed to suit your wiring.

| Parameter | Default | Effect |
| --- | --- | --- |
| `THRESHOLD` | 15° | Lower = more sensitive, higher = more forgiving |
| `ALERT_DELAY` | 3000 ms | Longer = fewer false alarms |

## Sample Serial Output

```
Smart Wearable Posture Detection System
Press button to calibrate.
Calibration started...
Sit straight and remain still.
Calibration successful!
Posture monitoring started.
Tilt Angle: 3.42 degrees | GOOD POSTURE
Tilt Angle: 18.77 degrees | BENDING - Waiting
Tilt Angle: 19.10 degrees | POOR POSTURE!
Tilt Angle: 4.05 degrees | GOOD POSTURE
```

## Limitations and Future Scope

- Uses only the accelerometer, so fast movements can briefly disturb the reading.
- Add **gyroscope fusion** (complementary or Kalman filter) for smoother angle estimates.
- Add **hysteresis** near the threshold to avoid flickering between states.
- Detect **pitch and roll separately** to tell forward slouching from sideways leaning.
- Add a **vibration motor** for silent alerts.
- Add a **Wi-Fi / Bluetooth mobile app** for posture logs and statistics.
- Make the threshold and delay adjustable at runtime.


## License

This project is released under the [MIT License](LICENSE). Add a `LICENSE` file to your repository, or replace this section with the license of your choice.
