# Little Dino

A green desk pet I made for Creative Embedded Systems at Columbia. I wanted a pet I could wake up just by reaching over. A belly-mounted HC-SR04 measures distance, and a LILYGO ESP32 draws the eyes, tracks care and listens for the next visit.

![Dino wakes from a nap and responds with pink hearts when my hand approaches](media/pet.gif)

[Design journal with six short demos](https://keira-columbia.github.io/creative-embedded-systems/final-project/) · [Local journal](index.html) · [Watch the nap and wake-up](media/nap.mp4) · [Arduino sketch](LittleDino/LittleDino.ino) · [Printable enclosure](design/)

## Gather the parts

- 1 original LILYGO TTGO T-Display V1.1 with ESP32, 1.14-inch 240 × 135 TFT, two buttons and soldered male headers. The S3 version has a different footprint and pinout.
- 1 HC-SR04 5 V ultrasonic module with four pins, 1 half-size 400-point solderless breadboard, 8 female-to-male jumpers and 5 identical 220 Ω resistors.
- USB-C data cable and computer, green PLA, FDM printer, removable tape and mounting tape. The display and buttons are already on the board.

## Wire it with USB disconnected

[Download the editable Fritzing breadboard sketch](circuit/LittleDino.fzz) · [Enlarge the diagram](circuit/wiring.svg)

![Breadboard view with the ESP32 at left, sensor at right and five resistors in the center](circuit/wiring.svg)

The diagram groups the four used pins on each device for clarity. Match the **printed pin names** on the hardware. Only A–E are shown. A through E in one numbered row share a contact. Different rows are isolated. Slide each female socket over a header pin and insert its male end in the listed hole.

| ESP32 | Hole | HC-SR04 | Hole |
|---|---|---|---|
| 5V · red | A1 | VCC · blue | E1 |
| GPIO26 · yellow | A3 | TRIG · white | E3 |
| GPIO27 · green | A14 | ECHO · gray | E6 |
| GND · black | A26 | GND · purple | E26 |

Bridge **B6–B10, C10–C14, B14–B18, C18–C22 and B22–B26** with one 220 Ω resistor each. Direction doesn't matter. Keep bare leads from touching each other. With the two silver cylinders facing you and pins down, sensor order from left is VCC, TRIG, ECHO, GND.

**Keep ECHO off the ESP32 until the divider is connected.** The nominal 5 V pulse goes through 440 Ω to row 14, then 660 Ω to ground. GPIO27 reads approximately 5 × 660 / 1100 = 3 V. Verify row 14 is the tap and both grounds share row 26. [HC-SR04 voltage divider background](https://learn.adafruit.com/distance-measurement-ultrasound-hcsr04/connect-the-sensor)

## Upload and test on the desk

1. In Arduino IDE, add https://espressif.github.io/arduino-esp32/package_esp32_index.json under Additional Boards Manager URLs. Install **esp32 by Espressif Systems 2.0.14** in Boards Manager and **TFT_eSPI by Bodmer 2.5.43** in Library Manager.
2. In the installed TFT_eSPI folder, back up `User_Setup_Select.h`. Comment out the default setup include and enable only `#include <User_Setups/Setup25_TTGO_T_Display.h>` as the display setup. Recheck after library updates.
3. Open [LittleDino.ino](LittleDino/LittleDino.ino), connect USB, select **LilyGo T-Display** (board ID `esp32:esp32:lilygo_t_display`) and the USB serial port. Upload with both buttons released. No network, credentials or companion app are needed.
4. Open Serial Monitor at 115200 baud. With USB on the left, bring a palm toward the sensor from beyond 29 cm. Expect HELLO within 25 cm, then PET after two close readings inside 20 cm. A reading of −1 indicates no valid echo. Withdraw for about half a second to repeat.
5. Top button feeds (+25 food). Bottom plays (+20 joy, −5 food, −15 energy) while energy is at least 15. Leave it alone for 10 seconds to see sleep, or play until energy drops below 15 and wait through the five-second Nap time warning. Sleep restores 5 energy every two seconds. A fresh approach or button press wakes it.

If the face is blank, check the display setup and board selection. If only −1 appears, unplug USB and check 5V, shared ground, TRIG and the row 14 tap. If PET appears only once, move fully away to reset the gesture.

## Print and assemble

Print [body](design/01-Body.stl) face down and [back](design/02-Back-flat.stl) flat with tail up. Use millimeters, 100% scale and the supplied orientation. Allow a bed area of at least 145 × 198 mm plus adhesion margins for the body. Slice separately if needed. Inspect the 1.24 mm walls, ledges, and port in layer preview. Use your printer's PLA profile. My lab estimate was about ten hours.

1. Disconnect power. Seat the screen behind the face with the USB port on Dino's left as you look at him. Check that both buttons can move freely. Feed the cable through the side opening and support it on the ledge.
2. Fit the sensor cylinders through the two belly holes with the pin header up. Secure the edges of both boards inside, keeping tape off the screen, moving buttons and transducers.
3. Secure the breadboard flat on the floor using its adhesive backing. Curve the leads loosely, check that the sockets are seated, then test again upright. Fit the tail facing out and use removable tape along the back seam for access.

[Inside my build](media/FE7.jpg) · [Assembled STEP](design/Pebble-flat.step) · [CadQuery source](design/flat.py). To regenerate in a fresh folder, install cadquery and trimesh with pip, then run `python flat.py`. The approximate clearance checks include the originally proposed side mount. The photo shows my final floor placement.

Kira Dabbagh · COMS BC 3930 · Fall 2026. See the [journal](index.html#credits) for project credits and prompt examples.
