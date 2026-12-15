# ESP32 OLED Arcade

An ESP32-hosted mini arcade with games drawn on a 128×64 SSD1306 I²C OLED. The OLED shows the game selection menu and gameplay, while a webpage hosted by the ESP32 lets you choose a game and sends its controls.

## Sketches

- **APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino** — **APEX OLED Arcade** with a five-button spaced gamepad web UI and **6 games**: Snake, Pong, Breakout, Flappy Bird, Car Racing, and Space Shooter.
- **ESP32_OLED_Arcade.ino** — Mini arcade with 3 games: Flappy Bird, Car Racing, and Space Shooter.
- **ESP32_Racing_Dashboard.ino** — Racing dashboard sketch.

## Games and controls

### APEX OLED Arcade (APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino)

- **Snake** — Steer the snake to eat food and grow without hitting walls or yourself.
- **Pong** — Move your paddle up/down to rally against the CPU.
- **Breakout** — Move the paddle left/right to bounce the ball and clear all bricks.
- **Flappy Bird** — Tap to flap through the pipes.
- **Car Racing** — Change lanes to dodge oncoming traffic.
- **Space Shooter** — Move the ship left/right and fire to clear the alien wave.

### ESP32 OLED Arcade (ESP32_OLED_Arcade.ino)

#### Flappy Bird
- Choose **FLAPPY BIRD** on the webpage to start.
- Tap **TAP TO FLAP**, press Space, or press Up Arrow to flap.
- Use **RESTART** to try again and **← CHOOSE ANOTHER GAME** to return to selection.

#### Car Racing
- Choose **CAR RACING** on the webpage to start.
- Use **LEFT** and **RIGHT** on the webpage, or the arrow keys, to change lanes.
- Traffic is spaced out for easier play, and crashes trigger as soon as the car sprites touch. Use **RESTART RACE** to try again and **← CHOOSE ANOTHER GAME** to switch games.

#### Space Shooter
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
3. Open `APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino` (or `ESP32_OLED_Arcade.ino`).
4. Connect the ESP32 by USB. Select **Tools → Board → esp32 → ESP32 Dev Module** and the correct serial port.
5. Click **Upload**. If it pauses at “Connecting…”, hold BOOT until uploading begins, then release it.
6. Open **Tools → Serial Monitor** at **115200 baud** and press EN/Reset. The monitor prints the Wi-Fi name, password, and address.

## Play

1. Connect your phone or computer to the ESP32 Wi-Fi network:
   - For `APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino`: SSID **ESP32-dipan**, Password **12345678**
   - For `ESP32_OLED_Arcade.ino`: SSID **ESP32-OLED-Arcade**, Password **arcadeplay32**
   If prompted about internet, choose to stay connected.
2. Open **http://192.168.4.1** in a regular browser while still connected to the ESP32 network.
3. Choose a game on the webpage. That game starts on the OLED.
4. Use the matching webpage controls to play or switch games.

The ESP32 serves the webpage locally; no router or internet is required.

## Project files

`	ext
ESP32-Racing-Dashboard/
├── APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino  # 6-game APEX OLED Arcade with 5-button gamepad UI
├── ESP32_OLED_Arcade.ino                            # 3-game Wi-Fi server, webpage controls, and OLED menu
├── ESP32_Racing_Dashboard.ino                       # Racing dashboard sketch
└── README.md                                        # Wiring and setup guide
`

## Customize

Change the Wi-Fi name and password near the top of the sketch. The password must be at least 8 characters.

## Troubleshooting

- **Page times out:** Make sure the browser device is connected to the ESP32 Wi-Fi network and open `http://192.168.4.1` again.
- **Wi-Fi does not appear:** Verify upload completed and check Serial Monitor at 115200 baud after reset.
- **OLED blank:** Check VCC/GND, SDA GPIO27, SCL GPIO14, OLED type, and I²C address.
- **GPIO27 not on the board:** Confirm that it is a classic ESP32 DevKit, not an ESP32-C3 variant.

## License

No license file is included. Add a license if you want to define how others may reuse or modify the project.