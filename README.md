# ESP32 OLED Race Dash

A small lane-racing game that runs on a 128×64 SSD1306 OLED connected to a classic ESP32 DevKit. The ESP32 creates its own Wi-Fi access point and serves a local webpage. Use the webpage buttons to steer the car shown on the OLED.

The game runs on the ESP32. The webpage is a controller and status dashboard.

## Features

- Three-lane car-racing game drawn on the OLED
- Touch-friendly left, right, start, and pause controls in a local webpage
- Keyboard steering with the left/right arrow keys or A/D
- Distance and speed status on the webpage and OLED
- Easy mode with slow traffic, more space between cars, and a forgiving collision point
- ESP32 access-point mode; no router, internet, Dabble, Bluetooth, or extra controller is required

## Hardware

- Classic ESP32 DevKit / ESP32 FM DevKit
- 128×64 SSD1306 I²C OLED module (4-pin: GND, VCC, SCL, SDA)
- USB data cable
- Phone or computer with Wi-Fi and a modern browser

### Wiring

Power the ESP32 off before wiring. Use the GPIO numbers printed on the board; `D` labels differ between board models.

| OLED module | ESP32 DevKit |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SDA | GPIO27 |
| SCL | GPIO14 |

The sketch expects the OLED at I²C address `0x3C`. The photo-ready OLED module in this project is external; the FM DevKit's own built-in OLED, if present, remains connected to its internal pins and is not the display wired by this sketch.

## Software requirements

- Arduino IDE 2.x
- Espressif ESP32 board package
- **U8g2** library by olikraus, installed through Arduino IDE Library Manager

`WiFi`, `WebServer`, and `Wire` are included with the ESP32 Arduino board package.

## Arduino IDE setup

1. Install Arduino IDE 2.x.
2. In **Boards Manager**, install the **esp32** board package by Espressif Systems if it is not already installed.
3. In **Library Manager**, search for **U8g2** and install the library by olikraus.
4. Open `ESP32_Racing_Dashboard.ino` from this folder. Keep the `.ino` file in a folder with the same name if Arduino IDE prompts about sketch folder names.
5. Connect the ESP32 by USB. Select **Tools → Board → esp32 → ESP32 Dev Module**, then select the correct port.
6. Click **Upload**. If upload remains at “Connecting…”, hold the board's BOOT button until the upload begins, then release it.
7. Open **Tools → Serial Monitor** at **115200 baud** and press the board's EN/Reset button. The monitor should print the Wi-Fi name, password, and local address.

## Connect and play

1. Connect your phone or computer to Wi-Fi network **ESP32-Race-Dash**.
2. Enter password **racegame32**. If asked, choose to stay connected even though the network has no internet.
3. While still connected to that Wi-Fi, open **http://192.168.4.1** in the device's regular browser.
4. Tap **START RACE**. The OLED shows the road, player car, and traffic.
5. Use **LEFT** and **RIGHT** on the webpage to steer. On a computer, use **← / →** or **A / D**. Press **PAUSE** to pause. After a crash, press **RACE AGAIN**.

Only devices connected to the ESP32's access point can open the page. Internet access is not needed.

## Project files

```text
ESP32_Racing_Dashboard/
├── ESP32_Racing_Dashboard.ino   # Arduino firmware, OLED game, Wi-Fi AP, and webpage
└── README.md                    # Wiring and setup instructions
```

## Customize

### Wi-Fi name and password

Edit these definitions near the top of the sketch, then upload again:

```cpp
const char* AP_SSID = "ESP32-Race-Dash";
const char* AP_PASSWORD = "racegame32";
```

The password needs at least 8 characters.

### Difficulty

In `updateGame()`, the easy mode is controlled by the pace and spawn interval. Lower `pace` or increase `spawnEvery` to make the race easier; do the reverse to make it harder.

## Troubleshooting

- **The webpage times out:** Confirm the phone/computer is connected to `ESP32-Race-Dash`, then open `http://192.168.4.1` again. Check Serial Monitor for the startup message.
- **The Wi-Fi network is missing:** Confirm the sketch uploaded successfully, press EN/Reset, and check Serial Monitor for `ERROR: Wi-Fi access point failed to start`.
- **OLED is blank or shows an old screen:** Confirm the wiring and that the entire updated sketch was uploaded. This sketch assumes a 128×64 SSD1306-compatible OLED at `0x3C`; some modules use `0x3D`.
- **Compilation says a library is missing:** Install **U8g2** in Library Manager and verify that the ESP32 board package is installed.
- **Pins do not exist on your board:** This wiring is for a classic ESP32 DevKit. GPIO27 is not available on ESP32-C3 boards. Confirm the chip/board model before using this pin assignment on other ESP32 variants.

## License

No license is included. Choose and add a license file if you want to define how others may reuse or modify the project.
