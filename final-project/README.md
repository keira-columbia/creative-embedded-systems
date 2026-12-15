# Little Dino

I made Little Dino for my final project in Creative Embedded Systems at Columbia. I wanted a pet I’d keep on my desk after the semester ended. The first interaction I pictured was sitting down to work, reaching over and watching him open his eyes.

The two silver circles on his belly are part of an ultrasonic sensor. When I bring my hand close, Dino says hello. If I reach a little closer, he takes it as a pet and little pink hearts appear beside his eyes.

![Dino wakes from a nap and responds with pink hearts when my hand approaches](media/pet.gif)

[Read my design journal and watch the six short demos](https://keira-columbia.github.io/creative-embedded-systems/final-project/) · [Arduino sketch](LittleDino/LittleDino.ino) · [3D print files](design/)

## What I used

I built and tested the circuit on my desk before printing the enclosure. You can try all of Dino’s interactions with just the electronics.

- 1 LILYGO TTGO T-Display V1.1 with an ESP32, soldered male headers, a 1.14-inch screen (240 × 135) and two built-in buttons
- 1 HC-SR04 ultrasonic sensor with four pins (5 V)
- 1 half-size, 400-point solderless breadboard
- 8 female-to-male jumper wires
- 5 identical 220 Ω resistors
- A USB-C data cable and a computer with Arduino IDE

For the body, I used green PLA, an FDM printer, mounting tape and removable tape. I designed the face opening around the original T-Display. The S3 version has different dimensions and pin locations.

## Wiring the belly sensor

I originally planned to use two 10 kΩ resistors, but the lab had 220 Ω ones. Five of those gave me a simple way to bring the sensor’s 5 V ECHO pulse down to about 3 V for the ESP32.

**Unplug USB before wiring. Never connect ECHO directly to GPIO27.**

[Download the editable Fritzing breadboard sketch](circuit/LittleDino.fzz) · [Enlarge the diagram](circuit/wiring.svg)

![Breadboard view with the ESP32 at left, sensor at right and five resistors in the center](circuit/wiring.svg)

I used just the A–E half of the breadboard. Those five holes connect across each numbered row, so A1 and E1 share power. The exception to watch for in the table is the signal coming back from the sensor. ECHO goes to E6 and the green wire goes to A14, with resistors between them.

With the silver cylinders facing you and the pins pointing down, the sensor pins read VCC, TRIG, ECHO and GND from left to right. Match the **pin labels** on your boards. The colors below are the ones I used. Slip each wire’s socket over the labeled pin and push the other end into the hole listed beside it.

| ESP32 | Hole | HC-SR04 | Hole |
|---|---|---|---|
| 5V · red | A1 | VCC · blue | E1 |
| GPIO26 · yellow | A3 | TRIG · white | E3 |
| GPIO27 · green | A14 | ECHO · gray | E6 |
| GND · black | A26 | GND · purple | E26 |

Place one 220 Ω resistor across each pair of holes in this order.

**B6–B10 → C10–C14 → B14–B18 → C18–C22 → B22–B26**

Either end of a resistor can go first. Keep the bare leads from touching. Before plugging in, check that both ground wires share row 26 and the green wire sits on row 14. That puts two resistors (440 Ω) between ECHO and GPIO27 and three (660 Ω) between GPIO27 and ground. The resulting voltage is 5 × 660 / 1100 ≈ 3 V.

[More on the HC-SR04 voltage divider](https://learn.adafruit.com/distance-measurement-ultrasound-hcsr04/connect-the-sensor)

## Getting Dino on the screen

These are the board and library versions I used. Once you upload the sketch, Dino runs entirely on the ESP32.

1. In Arduino IDE, add https://espressif.github.io/arduino-esp32/package_esp32_index.json under Additional Boards Manager URLs. Install **esp32 by Espressif Systems 2.0.14** in Boards Manager and **TFT_eSPI by Bodmer 2.5.43** in Library Manager.
2. In the installed TFT_eSPI folder, back up `User_Setup_Select.h`. Comment out the default setup include and enable only `#include <User_Setups/Setup25_TTGO_T_Display.h>` as the display setup. Recheck after library updates.
3. Open [LittleDino.ino](LittleDino/LittleDino.ino), connect USB, select **LilyGo T-Display** (board ID `esp32:esp32:lilygo_t_display`) and the USB serial port. Upload with both buttons released. No network, credentials or companion app are needed.

## Try saying hello

Turn the screen so the USB port is on your left. Open Serial Monitor at **115200 baud** and start with your hand about 30 cm from Dino’s belly. Move closer and look for `HELLO` at 25 cm, then `PET` after two readings within 20 cm. Pull your hand back past 29 cm for half a second before trying again.

I learned the most from this test. My first version expected me to hold my hand still for a full second. Watching the distances change in Serial Monitor helped me see why a quick wave rarely counted.

| What to try | How Dino responds |
|---|---|
| Press the top button | “Yum!” adds 25 food. |
| Press the bottom button | With at least 15 energy, a game adds 20 joy and costs 5 food and 15 energy. |
| Leave him alone for 10 seconds | His eyes close. He regains 5 energy every two seconds. |
| Play until energy drops below 15 | “Nap time” gives you five seconds to get his attention before he falls asleep. |
| Approach again or press a button | He wakes up. [Watch him wake up](media/nap.mp4) |

If the screen stays blank, check the board selection and display setup. A reading of `-1` means the sensor didn’t get a usable echo. If you only see `-1` with your palm in front of the sensor, unplug USB and check 5V, both grounds, TRIG and the green wire on row 14.

## Printing and assembly

The wires took up more room than I expected, especially where they curved above the breadboard. I left space for those loops and made the back removable so I could reach a loose connection without taking the face apart.

Print the [body](design/01-Body.stl) face down and the [back](design/02-Back-flat.stl) flat with the tail pointing up. Both files are already oriented for printing. Use millimeters, 100% scale and your printer’s PLA profile. The body needs about 145 × 198 mm of bed space plus room for a brim. You can print the pieces separately.

Check the 1.24 mm walls, ledges and USB opening in the slicer preview. The printer at the Design Center estimated about ten hours for mine, so I came back the next morning.

1. Disconnect power. Seat the screen behind the face with the USB port on Dino's left as you look at him. Check that both buttons can move freely. Feed the cable through the side opening and support it on the ledge.
2. Fit the sensor cylinders through the two belly holes with the pin header up. Secure the edges of both boards inside, keeping tape off the screen, moving buttons and transducers.
3. Secure the breadboard flat on the floor using its adhesive backing. Curve the leads loosely, check that the sockets are seated, then test again upright. Fit the tail facing out and use removable tape along the back seam for access.

[See how I arranged the electronics inside Dino](media/FE7.jpg)

## If you want to change the shape

I included the [assembled STEP model](design/Pebble-flat.step) and my [CadQuery script](design/flat.py). To rebuild the model, put the script in a fresh folder, install the dependencies with `python -m pip install cadquery trimesh` and run `python flat.py`. The clearance checks still include the side position I first considered for the breadboard. In the finished build, I mounted it on the floor so the back could come off freely.

Kira Dabbagh · COMS BC 3930 · Fall 2026 · [Project credits and prompts](https://keira-columbia.github.io/creative-embedded-systems/final-project/#credits)
