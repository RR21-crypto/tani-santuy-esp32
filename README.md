# Tani Santuy (ESP32-S3 pixel-art farm game)

A relaxed farm life game that runs on a **Waveshare ESP32-S3-Touch-LCD-4** (480×480 touch screen,
no GPU). You farm in the village of Desa Polos, walk through a town with traffic, enter shops,
talk to villagers and challenge them to tic-tac-toe, ular tangga (snakes and ladders) or chess.
Written in C with **ESP-IDF v6.1** and **LVGL 9.5**, and it keeps **30+ fps**.

The game runs as a self-contained modular app (`components/app_games/`) inside **Anna Hub v2**,
the smartphone-style OS from my [IoT Hub base](https://github.com/RR21-crypto/Iot_hub) (Ridge
frosted-glass UI with Day/Night/Auto themes, Control Center curtain, 60 fps Recent Apps, drag-and-drop
Home & Dock, Stream Deck with BLE HID & MQTT, MicroSD Files & Gallery, Store, and signed `.aota` OTA
updates).

<p align="center">
  <a href="https://github.com/RR21-crypto/tani-santuy-esp32/releases/download/v1.8.0/tani-santuy-demo.mp4">
    <img src="docs/demo_poster.jpg" width="360" alt="Demo video: Tani Santuy running on the board">
  </a>
  <br><sub>Demo video (53 s), recorded on the real board</sub>
</p>

| | | |
|---|---|---|
| ![Farm in the rain](docs/screenshots/farm_rain.png) | ![Town crossroads](docs/screenshots/town.png) | ![Town at night](docs/screenshots/town_night.png) |
| Kebun Mbah: the rain follows the real weather | Pusat Kota: cars stop for people | Night: lit windows and street lamps |
| ![Alun-alun](docs/screenshots/alun.png) | ![Warung](docs/screenshots/warung.png) | ![Chess](docs/screenshots/chess.png) |
| Alun-alun with villagers | Shops with visual-novel portraits | Chess against Mbah Wiryo |

## What's new in the Anna Hub v2 port (v2.1.0.0)

- **Modular component architecture:** lives cleanly inside `components/app_games/` with
  `HUB_REGISTER_APP(games_app)` and `CONFIG_ANNA_APP_GAMES`, keeping the base OS untouched.
- **Game Mode gesture protection:** `gestures_set_game_mode(true)` restricts bottom Home swipes to
  a narrow center strip (`72 px` deliberate pull-up) and disables side edge-back during gameplay so
  the floating joystick and bottom `A`/Bag buttons never accidentally exit the game. The top-left
  `<` button and Control Center pull-down stay active.
- **Smooth Control Center & Recents overlays (even with Bluetooth on):** the 20 ms game loop, 1 Hz
  tick, and mini-game timers automatically pause while Control Center or Recent Apps is animating or
  open, eliminating background map redraw contention.
- **PSRAM-backed RAM budget:** the direct LCD push buffer (`push_buf`, 8 KB) is allocated in PSRAM
  only while the game is open (total static `.bss` is just 5.8 KB), preserving full **Bluetooth HID
  + MicroSD** coexistence alongside Tani Santuy.
- **Anna Hub v2 visual integration:** uses the Inter UI font set (`ui_font_*`), dynamic weather
  icons via `weather_icons_get()`, Ridge Day/Night-aware Games menu, and baked frosted-glass Home
  launcher icon.

## The game

- **Farming:** dig, plant, water and harvest four crops, then ship them for coins. Buy seeds and
  bigger tools (3×3 hoe and watering can). The A button picks the right tool by itself.
- **A village to walk around:** nine screens joined at their edges: farm, a lane with houses for
  sale, a town crossroads with cars and traffic lights, the alun-alun, beach, village hall,
  river, ranch and an old mine. Villagers walk around and talk, and there are animals.
- **Shops you can enter:** minimarket, hardware store, pharmacy, warung and farm shop. The
  shopkeeper greets you with a large visual-novel style portrait, then sells seeds, tools, meals,
  jamu or snacks.
- **Stamina:** digging and watering make you tired. Food and jamu give stamina back, and it fills
  up again each new day.
- **Mini games against villagers:**
  - **Tic-tac-toe** with Rizky and Sari.
  - **Ular tangga** (snakes and ladders) with Bimo and Nisa.
  - **Chess** with Pak RT Darto, Mas Eko and Mbah Wiryo, from easy to hard.

  The first win of the day against each villager pays coins.
- **Time and weather:** fast time (1 day = 4 minutes) or real time. Day and night lighting with
  lit windows. When it rains outside your house (live weather), it rains on your farm and waters
  the crops.
- **Controls:** floating joystick + A button, or tap to walk. Progress is saved in NVS flash and
  survives firmware updates.

<p align="center"><img src="docs/screenshots/ular.png" width="360" alt="Ular tangga"></p>

## Technical highlights

- **30+ fps on a microcontroller.** The map is a 480×416 canvas in PSRAM, with day/night applied
  through colour lookup tables.
  - Rain drops and other small changes are written straight to the LCD, skipping LVGL's
    per-area overhead.
  - Moving to a new area draws one tile row per frame instead of the whole screen at once.
  - Measured: the game loop runs at about 48 ticks/s, the slowest LVGL frame on the map is
    27 ms, and mini game frames stay under 11 ms.
- **Chess engine on the device.**
  - Full legal move generation (castling, en passant, promotion), verified on the board with
    perft: 8,902 positions at depth 3 from the start, 2,039 at depth 2 for "Kiwipete".
  - The bot is an alpha-beta search with quiescence and a node limit. Each opponent gets a
    different depth and an amount of randomness, so the easy ones make human-looking mistakes.
  - The bot thinks in its own low-priority FreeRTOS task (0.03–1.5 s), so the screen keeps moving.
- **Art pipeline.**
  - Python scripts (`tools/make_farm_art.py`, `tools/farm_portraits.py`) build every picture into
    RGB565 C arrays.
  - Ground, buildings, people and cars come from Kenney's CC0 packs (`tools/assets/kenney/`),
    recoloured and autotiled.
  - The farmer, crops, animals, shop furniture and the 64×72 anime portraits are drawn by code.
- **World as data.** Areas are 15×13 character maps with a legend (`farm_world.c`). Roads, sand,
  water and fences join up with their neighbours automatically.
- **Saves that survive updates.** The game state is a versioned struct in NVS with migration from
  older versions and spare bytes reserved for new fields.
- **Testable hardware.** A USB dev console takes screenshots, sends touches and runs game
  commands. That made scripted playtests and an on-device selftest (game rules, chess perft, bot
  timing) possible.
- **Fits comfortably in flash.** The full Anna Hub v2 + Tani Santuy firmware is **3.08 MB** in a
  dual **4 MB** OTA slot (27% free), with ECDSA P-256 signed updates over WiFi or MicroSD.

## Hardware

- Waveshare ESP32-S3-Touch-LCD-4, **board revision V3.0** (TCA9554 IO expander at I2C `0x20`).
  V4.0 boards use a different IO expander and need Waveshare's newer BSP.
- ESP32-S3 N16R8: 16 MB Flash and 8 MB Octal PSRAM
- ST7701 480×480 RGB565 panel, GT911 touch, PCF85063 RTC, 1-bit MicroSD slot

## Build and flash

1. Install [ESP-IDF v6.1](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/).
2. Build and flash with a USB cable (the first flash must be by cable):
   ```
   idf.py set-target esp32s3
   idf.py build flash monitor
   ```
3. On the board: **Settings > WiFi > Scan**, pick your 2.4 GHz network (WiFi is needed for clock
   and live weather). Then open **Games > Tani Santuy**.

### Updating over WiFi or MicroSD (Signed `.aota`)

1. Bump `PROJECT_VER` in the top-level `CMakeLists.txt` and run `idf.py build`.
2. Sign the firmware binary with your ECDSA P-256 private key:
   ```
   python tools/sign_ota.py build/anna_display.bin tani_santuy.aota --key /path/to/anna_ota_priv.pem
   ```
3. Either:
   - **WiFi:** open the address shown in **Settings > Update** or **Store > Editions**
     (e.g. `http://192.168.1.x/`), enter the 4-digit PIN, and upload the `.aota` file, or
   - **MicroSD:** copy the `.aota` file to `/sdcard/anna/firmware/` and tap **Install** in **Store**
     or **Files**.

### Dev console (testing from a computer)

With the board on USB, `tools/board.py` talks to the firmware over the USB serial console (close
any serial monitor first):
```
python tools/board.py shot screen.png        # screenshot as PNG
python tools/board.py tap 240 300            # touch the screen
python tools/board.py open Games             # open an app by name
python tools/board.py cmd mem                # internal RAM & PSRAM free
python tools/board.py cmd farm state         # game state (while the game is open)
python tools/board.py cmd farm selftest      # rules, save migration, chess perft and bot timing
python tools/board.py cmd farm mg 7          # start the chess game against Mbah Wiryo
```
Run `python tools/board.py cmd help` and `cmd farm` for the full lists. The port is `COM3` by
default (`--port` or the `BOARD_PORT` environment variable to change it).
