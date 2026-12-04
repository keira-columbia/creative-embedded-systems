# Before You Leave

A weather reminder for the moment before heading outside. A LILYGO TTGO T-Display fetches the Morningside Heights forecast, lists what to bring, and moves an SG90-driven arrow between matching symbols on a custom printed stand.

![The assembled pointer moving during a real-weather demonstration](media/working.gif)

[Read the design story and watch the videos](https://keira-columbia.github.io/creative-embedded-systems/module-4/) · [Full live demonstration](media/live-demo.mp4)

## What's here

- `firmware/BeforeYouLeave/`: Arduino sketch, recommendation rules, Wi-Fi template.
- `firmware/test_rules.cpp`: checks for thresholds and combined recommendations.
- `cad/`: editable STEP files, printable STLs, and the CadQuery source that generated them.
- `media/`: photographs, edited process clips, and the demonstration GIF.
- `index.html`: the individual design write-up.

## Parts and wiring

Use the original ESP32 **TTGO T-Display (135 × 240 screen)**, an SG90 servo with its supplied plastic arm and center screw, three jumper wires, a USB data cable, and the printed parts below. This build used insulating foam spacers and clear tape for mounting, plus marker to darken the symbols. It is not an enclosed or weatherproof product.

Disconnect power before changing wiring.

| SG90 wire | TTGO connection |
|---|---|
| Brown: ground | G / GND |
| Red: power | 5V |
| Orange/yellow: signal | GPIO27 |

The prototype used USB power through the TTGO. If the servo causes resets or struggles under load, use a suitable regulated 5V servo supply with a shared ground. Do not power the servo from a GPIO. Keep the arrow clear of the panel and wires.

## Print and assemble

1. Print **one** `cad/rack-panel.stl`, **one** `cad/pointer-stock-horn-adapter.stl`, and **two** copies of `cad/foot-print-two.stl`. Alternatively, `ALL-4-PARTS-ON-ONE-PLATE.stl` contains all four parts—do not print both sets. Import in millimeters at 100% scale.
2. The panel prints with the flat back on the bed and icons up; the arrow and feet print on their broad flat faces. Ask the lab to slice for its actual printer/material. The MakerBot Sketch Sprint showed a 1 h 41 min estimate for my job; that is not a guarantee for other settings. Suggested starting settings were PLA, 0.20 mm layers, 3 walls, 15% infill, no supports; the exact settings used by the lab were not recorded.
3. Check fit before forcing anything. The panel is 150 × 130 × 3 mm (plus raised details); the servo opening is 13.5 × 24 mm; each foot has a 3.4 mm slot. Optional `fit-coupon.stl` and `fit-test-tab.stl` test those interfaces. Slide the panel's lower edge into the two feet.
4. Secure the servo at the central opening with its shaft facing the front. Mount the TTGO below it, with the screen, USB port, and buttons accessible. Leave clearance behind its soldered pins and jumper connectors using insulating spacers; do not press them flat against the panel.
5. With the servo commanded to its center position, disconnect power and fit the supplied plastic arm pointing toward the umbrella. Secure with its matching center screw. The printed arrow is an **adapter over that arm**, not a printed replacement for its toothed socket. Its center hole leaves screw access. The paired small holes were intended for thread; my final prototype used clear tape after the thread attachment did not work reliably. Check for slipping and rubbing.
6. Darken the raised symbols if desired. Keep marker and tape away from moving joints and electrical contacts. Calibrate after final assembly.

## Set up and upload

1. Install Arduino IDE and Espressif's **ESP32 board package 2.0.14**. This sketch uses the core 2.x LEDC interface; core 3.x is not a drop-in substitute.
2. Install **TFT_eSPI 2.5.43** and **Arduino_JSON 0.2.2**. In TFT_eSPI's `User_Setup_Select.h`, disable the default `User_Setup.h` include and enable `User_Setups/Setup25_TTGO_T_Display.h`.
3. Copy `secrets.example.h` to `secrets.h` in the sketch folder. Enter your compatible 2.4 GHz Wi-Fi name and password (empty string for an open network). The demonstrated build used Barnard Guest. A laptop's Wi-Fi choice does not configure the ESP32; networks needing browser sign-in may not work directly.
4. Open `firmware/BeforeYouLeave/BeforeYouLeave.ino`. Select **ESP32 Dev Module**, the board's serial port, and upload speed **115200**. Install the appropriate CH9102/CHxxx driver if this TTGO does not appear as a port.
5. Upload once. Afterward, USB supplies power and the program starts automatically. `setRotation(3)` matches my mounted display; change orientation if mounting yours differently. `secrets.h` is deliberately excluded from Git.

## Calibrate the physical arrow

Positions depend on how the arm was installed. Do not force the powered shaft by hand.

- While running, hold both buttons about 1.2 seconds, then release. The display enters **ALIGN POINTER** at COAT.
- Tap GPIO0 to reduce the pulse by 10 µs or GPIO35 to increase it. Hold both again and release to save and advance: coat → scarf → umbrella → hat → sunglasses → idle.
- After saving idle, normal operation resumes. Values persist through unplugging. The code also contains the one-time mirrored-direction correction used on my build; the `directionFixed` preference prevents it from reapplying every boot.
- For initial assembly only, Serial Monitor at 115200 accepts `u` to hold the umbrella position and `l` to resume live operation. `0`–`5` select a calibration item and `s` saves it. The default umbrella pulse is 1500 µs. If the arm cannot reach the icons within calibration limits, disconnect power and refit the arm rather than forcing it.

## What the weather rules mean

The request uses latitude **40.8075**, longitude **−73.9626**, and `America/New_York`. It combines the current and next two hourly forecast slots, not an exact rolling three-hour measurement.

| Recommendation | Condition |
|---|---|
| Coat | Lowest forecast apparent temperature < 15°C |
| Scarf | Lowest forecast apparent temperature < 8°C |
| Umbrella | Highest rain probability ≥ 40%, with no thunderstorm code |
| Sun hat | Highest UV index ≥ 3 |
| Sunglasses | Highest UV ≥ 3 **or** current daylight with weather code 0, 1, or 2 |

These are adjustable design choices. Independent conditions can select several items. Thunderstorm codes 95, 96, or 99 trigger a screen warning and suppress the umbrella recommendation; this is not a comprehensive weather-alert service.

The screen separates **Feels now** from **Forecast low**. A successful fetch is followed by a four-minute wait before the next request; failed requests retry after 15 seconds. The arrow visits selected items roughly every 2.5 seconds. With one item it stays there. With no item it parks at idle.

Ordinary use needs no buttons. GPIO0 returns to live mode. Hold GPIO35 for three seconds to enter clearly labeled **SAMPLE WEATHER**; tap it to cycle examples. Failed refreshes retain the last successful reading as **SAVED WEATHER / OFFLINE**. Before any successful fetch, the screen waits for data.

## Checks and limitations

Run `c++ -std=c++11 firmware/test_rules.cpp -o /tmp/weather-rules && /tmp/weather-rules` from this folder. Firmware compilation, printable closed meshes, and physical coat/scarf and coat/sunglasses operation were checked. Every possible real forecast was not tested. Tape can loosen, and the exposed electronics need indoor use. The prototype uses `setInsecure()` for HTTPS; a permanent version should verify server certificates.

Weather source: [Open-Meteo](https://open-meteo.com/en/docs). CAD was generated with ChatGPT assistance using CadQuery; source geometry and STEP/STL exports are included. [AI assistance and example prompts](https://keira-columbia.github.io/creative-embedded-systems/module-4/#ai).
