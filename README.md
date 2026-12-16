# APEX OLED Arcade

A phone-controlled mini arcade built with an ESP32 and a 128×64 SSD1306 I²C OLED display. The ESP32 hosts a local Wi-Fi access point, serves a five-button controller webpage, runs six arcade games, and draws the action on the OLED.

> For a visual project overview, see [APEX_OLED_Arcade_Project_Introduction.pdf](APEX_OLED_Arcade_Project_Introduction.pdf).

## Photos

| Web Interface | OLED Breadboard | Full Setup |
|---|---|---|
| ![Web Interface](images/web_interface.jpg) | ![OLED Breadboard](images/oled_breadboard.jpg) | ![Full Setup](images/full_setup.jpg) |

## How it works

`	ext
PHONE (Controller webpage) ──▶ ESP32 (Wi-Fi + game logic) ──▶ OLED (128×64 display)
`

1. The ESP32 starts its local Wi-Fi access point and web server.
2. Your phone or computer joins that network and opens the controller webpage at `http://192.168.4.1`.
3. Each button press sends a command to the ESP32, which updates the active game and redraws the OLED. No router or external internet connection is required.

## Six included games (APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino)

| Game | Goal | Main input |
|---|---|---|
| **Snake** | Eat food and avoid walls and your own body. | Four directions |
| **Pong** | Keep the ball in play against the computer paddle. | Up / Down |
| **Breakout** | Bounce the ball into bricks with your paddle. | Left / Right |
| **Flappy Bird** | Flap through the gaps between pipes. | Up / Centre |
| **Car Racing** | Switch lanes to avoid traffic. | Left / Right |
| **Space Shooter** | Move the ship and fire at aliens. | Left / Right / Centre |

## Controller and controls

The webpage has five large touch buttons (four direction buttons and a centre action button), plus controls to return to the game list and restart the current game. Each press sends one command; holding a button does not repeat movement.

| Button | Use |
|---|---|
| **Up / Down** | Change direction in Snake, move the Pong paddle, or flap in Flappy Bird. |
| **Left / Right** | Steer in Snake, Breakout, Car Racing, and Space Shooter. |
| **Centre action** | Flap in Flappy Bird or fire in Space Shooter. |

## Hardware

- Classic ESP32 DevKit or ESP32 FM DevKit
- 128×64 SSD1306 I²C OLED module (4-pin: GND, VCC, SCL, SDA)
- Jumper wires and USB data cable / suitable power
- Phone, tablet, or computer with Wi-Fi and a modern browser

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

## Software and scores

- Arduino IDE 2.x
- Espressif ESP32 board package (`WiFi`, `WebServer`, and `Wire` are included)
- **U8g2** library by olikraus, installed from Arduino IDE Library Manager

The main loop handles web requests and updates the active game on a timed frame rate. Scores and best score are displayed; the best score is held in memory and is not saved after power is removed.

## Upload

1. Install the ESP32 board package through Boards Manager if needed.
2. Install **U8g2** through Library Manager.
3. Open `APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino`.
4. Connect the ESP32 by USB. Select **Tools → Board → esp32 → ESP32 Dev Module** and the correct serial port.
5. Click **Upload**. If it pauses at “Connecting…”, hold BOOT until uploading begins, then release it.
6. Open **Tools → Serial Monitor** at **115200 baud** and press EN/Reset.

## Play

1. Connect your phone or computer to the ESP32 Wi-Fi network:
   - **APEX OLED Arcade (APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino):** SSID **ESP32-dipan**, Password **12345678**
   - **ESP32 OLED Arcade (ESP32_OLED_Arcade.ino):** SSID **ESP32-OLED-Arcade**, Password **arcadeplay32**
   If prompted about internet, choose to stay connected.
2. Open **http://192.168.4.1** in a regular browser while still connected to the ESP32 network.
3. Choose a game on the webpage to start it on the OLED and play using the five-button controller.

## Project files

`	ext
ESP32-Racing-Dashboard/
├── APEX_OLED_ARCADE_SPACED_FIVE_BUTTON_GAMEPAD.ino  # 6-game APEX OLED Arcade with 5-button gamepad UI
├── APEX_OLED_Arcade_Project_Introduction.pdf        # Project overview and presentation slides
├── ESP32_OLED_Arcade.ino                            # 3-game Wi-Fi server, webpage controls, and OLED menu
├── ESP32_Racing_Dashboard.ino                       # Racing dashboard sketch
└── README.md                                        # Wiring and setup guide
`

## Possible future improvements

- Save high scores persistently
- Add sound or vibration feedback
- Create more games and difficulty levels
- Build a portable enclosure with a battery

## Troubleshooting

- **Page times out:** Make sure the browser device is connected to the ESP32 Wi-Fi network and open `http://192.168.4.1` again.
- **Wi-Fi does not appear:** Verify upload completed and check Serial Monitor at 115200 baud after reset.
- **OLED blank:** Check VCC/GND, SDA GPIO27, SCL GPIO14, OLED type, and I²C address.
- **GPIO27 not on the board:** Confirm that it is a classic ESP32 DevKit, not an ESP32-C3 variant.

## License

No license file is included. Add a license if you want to define how others may reuse or modify the project.