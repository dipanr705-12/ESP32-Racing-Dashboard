# ESP32 OLED Arcade

An ESP32-hosted mini arcade with three games drawn on a 128×64 SSD1306 I²C OLED: Flappy Bird, three-lane car racing, and Space Shooter. The OLED shows the game selection menu and gameplay. A webpage hosted by the ESP32 lets you choose a game and sends its controls.

## Games and controls

### Flappy Bird

- Choose **FLAPPY BIRD** on the webpage to start.
- Tap **TAP TO FLAP**, press Space, or press Up Arrow to flap.
- Use **RESTART** to try again and **← CHOOSE ANOTHER GAME** to return to selection.

### Car Racing

- Choose **CAR RACING** on the webpage to start.
- Use **LEFT** and **RIGHT** on the webpage, or the arrow keys, to change lanes.
- Traffic is spaced out for easier play, and crashes trigger as soon as the car sprites touch. Use **RESTART RACE** to try again and **← CHOOSE ANOTHER GAME** to switch games.

### Space Shooter

- Choose **SPACE SHOOTER** on the webpage to start.
- Use the left/right controls to move the ship and hold **FIRE** to shoot the aliens.
- On a keyboard, use the left/right arrows or A/D to move and hold Space or Up Arrow to fire.
- Clear the alien wave to score a bonus. Use **RESTART SPACE SHOOTER** to try again.

## Hardware

- Classic ESP32 DevKit or ESP32 FM DevKit
- 128×64 SSD1306 I²C OLED module (4-pin: GND, VCC, SCL, SDA)
- USB data cable
- Phone or computer with Wi-Fi and a modern browser

### OLED wiring

Power the ESP32 off before wiring. Use the GPIO numbers printed on the board; D pin labels differ by model.

| OLED pin | ESP32 DevKit |
|---|---|
| GND | GND |
| VCC | 3V3 |
| SDA | GPIO27 |
| SCL | GPIO14 |

The sketch expects OLED I²C address `0x3C`. If your OLED uses `0x3D`, change `oled.setI2CAddress(0x3C << 1);` to `oled.setI2CAddress(0x3D << 1);`.

> GPIO27 is available on classic ESP32 DevKit boards, but not ESP32-C3 boards. This wiring/code targets the classic ESP32.

## Software

- Arduino IDE 2.x
- Espressif ESP32 board package
- **U8g2** library by olikraus, installed from Arduino IDE Library Manager

`WiFi`, `WebServer`, and `Wire` are included with the ESP32 Arduino board package.

## Upload

1. Install the ESP32 board package through Boards Manager if needed.
2. Install **U8g2** through Library Manager.
3. Open `ESP32_OLED_Arcade.ino`.
4. Connect the ESP32 by USB. Select **Tools → Board → esp32 → ESP32 Dev Module** and the correct serial port.
5. Click **Upload**. If it pauses at “Connecting…”, hold BOOT until uploading begins, then release it.
6. Open **Tools → Serial Monitor** at **115200 baud** and press EN/Reset. The monitor prints the Wi-Fi name, password, and address.

## Play

1. Connect your phone or computer to Wi-Fi **ESP32-OLED-Arcade**.
2. Password: **arcadeplay32**. If prompted about internet, choose to stay connected.
3. Open **http://192.168.4.1** in a regular browser while still connected to the ESP32 network.
4. Choose **FLAPPY BIRD**, **CAR RACING**, or **SPACE SHOOTER** on the webpage. That game starts on the OLED.
5. Use the matching webpage controls. Select **← CHOOSE ANOTHER GAME** to switch games.

The ESP32 serves the webpage locally; no router or internet is required.

## Project files

```text
ESP32_OLED_Arcade/
├── ESP32_OLED_Arcade.ino   # Wi-Fi server, webpage controls, OLED menu, and both games
└── README.md               # Wiring and setup guide
```

## Customize

Change the Wi-Fi name and password near the top of the sketch. The password must be at least 8 characters. For Flappy Bird, `GAP_H` changes pipe opening size, gravity and flap velocity change flight feel, and pipe x movement changes speed. For racing, the `pace` and `spawnEvery` values in `updateRace()` change difficulty.

## Troubleshooting

- **Page times out:** Make sure the browser device is connected to `ESP32-OLED-Arcade` and open `http://192.168.4.1` again.
- **Wi-Fi does not appear:** Verify upload completed and check Serial Monitor at 115200 baud after reset.
- **OLED blank:** Check VCC/GND, SDA GPIO27, SCL GPIO14, OLED type, and I²C address.
- **GPIO27 not on the board:** Confirm that it is a classic ESP32 DevKit, not an ESP32-C3 variant.

## License

No license file is included. Add a license if you want to define how others may reuse or modify the project.
