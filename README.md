# Smart Authentication System — ESP32-S3

**Programming 3 Final Project — Fall 2026**
**Student:** Habte Kidane

A 4-digit keypad lock built on the ESP32-S3. Type the right code and the RGB LED turns green and the LCD shows live MPU-6050 readings (accel, gyro, temp). Type the wrong code and it turns red. The MPU-6050 (3.3 V) and the LCD1602 (5 V) share one I²C bus on GPIO 38/37 through a 2N7000 MOSFET level shifter.

---

## Demo Video

> **[Add video here]** — drag the .mp4 into this README on GitHub, or paste your OneDrive / unlisted YouTube link.

## Circuit Photo

<img width="500" alt="Circuit photo" src="https://github.com/user-attachments/assets/f9d8bdc5-c14b-42bd-8d12-d9f343427d0a" />

---

## Components

| Component | Qty | What it does |
|---|---|---|
| ESP32-S3-DevKitC-1 (N16R8) | 1 | Main microcontroller, I²C master |
| 4×4 matrix keypad | 1 | PIN entry (0–9), `*` clears |
| RGB LED (common anode) + 330 Ω | 1 + 3 | Blue = idle, Green = granted, Red = denied |
| MPU-6050 | 1 | Accel, gyro and temperature (0x68) |
| LCD1602 + PCF8574 backpack | 1 | Prompts, status and sensor readings (0x27) |
| 2N7000 MOSFET | 2 | 3.3 V ↔ 5 V I²C level shifter (SDA + SCL) |
| 10 kΩ resistor | 4 | 2 pull-ups to 3.3 V, 2 pull-ups to 5 V |

## Pinout

| Signal | GPIO | Notes |
|---|---|---|
| I²C SDA (shared) | 38 | MPU SDA + 2N7000 source, 10 kΩ to 3.3 V |
| I²C SCL (shared) | 37 | MPU SCL + 2N7000 source, 10 kΩ to 3.3 V |
| RGB Red | 4 | common anode, LOW = on |
| RGB Green | 5 | common anode, LOW = on |
| RGB Blue | 6 | common anode, LOW = on |
| Keypad rows 1–4 | 9, 10, 11, 12 | outputs |
| Keypad cols 1–4 | 13, 14, 15, 16 | inputs, internal pull-up |
| LCD VCC | 5V pin | 5 V rail (also feeds the drain pull-ups) |
| MPU VCC | 3V3 pin | AD0 → GND (address 0x68) |

### Level shifter (one 2N7000 per line)
- **Source** → 3.3 V side (ESP32 GPIO + MPU) + 10 kΩ to 3.3 V
- **Gate** → 3.3 V
- **Drain** → 5 V side (LCD) + 10 kΩ to 5 V

When either side pulls the line LOW the MOSFET passes the LOW across. When nobody pulls, each side stays HIGH at its own voltage, so the 5 V never reaches the ESP32.

---

## How It Works

| State | Trigger | RGB | LCD | Serial |
|---|---|---|---|---|
| Idle | boot / after a cycle | Blue | `Enter Key Code:` + `*` per digit | `System running...` every ~2 s |
| Access Granted | correct PIN | Green (5 s) | `Access Granted!` → Accel → Gyro → Temp (3 s each) | `Access Granted` + live accel/gyro/temp |
| Access Denied | wrong PIN | Red (2 s) | `Access Denied!` → back to idle | `Access Denied` |
| Clear | `*` key | Blue | `Cleared!` (1 s) → `Enter Key Code:` | `PIN entry cleared.` |

## Code Structure (Multi-File HAL)

```
smart_auth/
├── CMakeLists.txt
└── main/
    ├── CMakeLists.txt     registers main.c, io_hal.c, i2c_devices.c
    ├── main.c             pin check logic, states and timing
    ├── io_hal.h / .c      keypad scanning + debounce, rgb led colours
    └── i2c_devices.h / .c shared i2c bus, mpu6050 read, lcd1602 driver
```

`main.c` only has the logic. All the hardware stuff is in the HAL files so `main.c` just calls things like `keypad_read()`, `rgb_green()`, `lcd_line()` and `mpu_read()`.

## Build & Flash

ESP-IDF v5.2+:
```
idf.py set-target esp32s3
idf.py build flash monitor
```
The default PIN is `1234` (change `password` in `main.c`).

---

## Problems I Ran Into

| Problem | Cause | Fix |
|---|---|---|
| I²C scan found 0 devices | MPU SCL was on the 2N7000 gate (middle pin) | moved it to the source (left pin) |
| SDA stuck LOW | no 5 V on the drain side, so the MOSFET pulled SDA down | added a 5 V rail from the ESP32 5V pin |
| still 0 devices | sources were on GPIO 36/37 instead of 37/38 | moved them to 38 (SDA) and 37 (SCL) |
| LED yellow at idle, pink/light blue instead of green/red | RGB LED is common anode (LOW = on) | added `!` in `rgb_set()` to flip the values |
| keypad on strapping pins (0, 45) | bad first pin choice | moved keypad to GPIO 9–16 |
