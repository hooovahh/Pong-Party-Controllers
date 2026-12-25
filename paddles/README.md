# Paddles: two Atari 2600 paddles as a Bluetooth gamepad

An ESP32 reads a pair of original Atari paddles, which share one plug, and shows up on the PC as a
Bluetooth gamepad named **`Pong-Paddles-P12`**.

> **The paddles need a small change first:** you add one ground wire inside each one. See
> [step 1](#1-change-the-paddles).

![A pair of original Atari 2600 paddles](images/paddles.jpg)

| Control | Shows up as |
|---|---|
| Paddle A | X axis |
| Paddle B | Y axis |
| Fire A | Button 1 |
| Fire B | Button 2 |

## Parts

| Qty | Part | For |
|---|---|---|
| 1 | Pair of Atari 2600 paddles | |
| 1 | ESP32 DevKit, 30-pin (ESP-WROOM-32) | |
| 1 | LM358 op-amp, 8-pin DIP | lets the ESP32 read the paddles accurately |
| 2 | 1 kΩ resistor | op-amp outputs |
| 3 | 0.1 µF ceramic capacitor ("104") | one per output, one at the op-amp's power pins |
| 2 | 100 kΩ resistor (optional) | helps the axis reach the very bottom |
| 1 | 9-pin (DE-9) male connector | for the paddles' plug |

## 1. Change the paddles

Inside each paddle is a 1 MΩ potentiometer with three lugs, but Atari only used two. That works for
the 2600's timing trick, not for an ESP32, which reads a voltage. So the third lug needs a wire:

- Open each paddle and run a wire from the potentiometer's **unused lug to ground (pin 8)**.

Now one end of the potentiometer gets 3.3 V, the other end is ground, and the middle lug gives a
voltage that follows the knob. The fire buttons need no changes.

If the reading jumps about, the potentiometer is dirty, which is common at this age. Contact cleaner
usually fixes it. If you replace it, any linear value works as long as the shaft fits.

## 2. Build the op-amp circuit

A 1 MΩ potentiometer is too weak a signal for the ESP32 to read directly. One LM358 has two
amplifiers, one for each paddle, and each just copies its input.

```
LM358 from above, notch at the top

                         ┌───────∪───────┐
       to 1 kΩ ── OUT1 ──┤ 1           8 ├── V+   ── 5 V
 join to pin 1 ── −IN1 ──┤ 2           7 ├── OUT2 ── to 1 kΩ
       wiper A ── +IN1 ──┤ 3           6 ├── −IN2 ── join to pin 7
           GND ── V−   ──┤ 4           5 ├── +IN2 ── wiper B
                         └───────────────┘
```

- **Paddle A:** wiper A to pin 3. Join pins **1 and 2**. From pin 1, 1 kΩ to GPIO34, and 0.1 µF from
  GPIO34 to GND.
- **Paddle B:** wiper B to pin 5. Join pins **7 and 6**. From pin 7, 1 kΩ to GPIO35, and 0.1 µF from
  GPIO35 to GND.
- **Power:** pin 8 to 5 V, pin 4 to GND, and 0.1 µF between them, close to the chip.
- **Optional:** 100 kΩ from pin 1 to GND, and from pin 7 to GND.

> **Don't forget the two jumpers (1 to 2, and 7 to 6).** Without them the axis sits at 0 and nothing
> you do to the knob changes it.

## 3. Connect everything

| From | To |
|---|---|
| Paddle plug pin 7 (supply for both potentiometers) | ESP32 **3V3**, *not* 5 V |
| Paddle plug pin 8 (ground for both, and the buttons) | GND |
| Paddle plug pin 9 (wiper A) | LM358 pin 3 |
| Paddle plug pin 5 (wiper B) | LM358 pin 5 |
| Paddle plug pin 3 (fire A) | ESP32 **D25** |
| Paddle plug pin 4 (fire B) | ESP32 **D26** |
| LM358 pin 1, through 1 kΩ | ESP32 **D34** |
| LM358 pin 7, through 1 kΩ | ESP32 **D35** |
| LM358 pin 8 | 5 V (the ESP32's **VIN** pin, when it's powered by USB) |
| LM358 pin 4 | GND |

All the grounds must be joined. Before you plug in USB, use a meter to check that neither 3V3 nor VIN
is shorted to GND.

![The ESP32 and the op-amp circuit on a piece of perfboard, inside the box](images/inside.jpg)

## The case

Any project box works if it has room for the board, a hole for the paddles' plug and a hole for USB.

To print the one pictured, open [`case/paddle-box-and-lid.3mf`](case/paddle-box-and-lid.3mf) in
PrusaSlicer. The box is about 62 × 92 × 53 mm, and the lid is held on by four M3 screws, 6 to 12 mm
long. The file is set up for a Prusa MK3.5 with PLA, 0.2 mm layers and 15% infill, so choose your own
printer before you slice it.

The box is a remix of designs by zx82net and Waebis-Lab, and has
[its own license](case/README.md): free to share and change, but not commercially.

![The finished box, with the paddle connector at the back and USB at the front](images/box.jpg)

## Load the firmware

You need a USB cable that carries data (some only charge) and Chrome or Edge.

1. Plug the ESP32 into the PC. If no new COM port appears in Device Manager, install the driver for
   the board's USB chip, usually **CP210x** or **CH340**.
2. Download [`firmware/pong-paddles-p12.bin`](firmware/pong-paddles-p12.bin).
3. Open Espressif's [ESP Tool](https://espressif.github.io/esptool-js/) in the browser. Under
   **Program**, connect and pick the board's port.
4. Set **Flash Address** to `0x0`, choose the file, and program it.
5. Unplug the board and plug it in again. The blue LED should blink slowly.

If it won't connect, hold the board's **BOOT** button while you connect.

This also clears any saved pairing, so if you're updating a controller you've used before, remove
`Pong-Paddles-P12` from Windows' Bluetooth settings and pair it again.

## Check it

Open Windows' game controller test (press Windows+R, type `joy.cpl`) once it's paired, or watch the
raw numbers over USB at 115200 baud in any serial monitor:

```
A raw=2048  B raw=1977  | fireA=0 fireB=0  conn=0
```

Each `raw` should run from about 0 to about 4095 as you turn its knob from end to end.

- **Always 0:** check the LM358's two jumpers.
- **Doesn't reach both ends:** check that the potentiometer's third lug really goes to pin 8. You can
  also set the range yourself with `POT_RAW_MIN_A` and the lines under it in `src/main.cpp`.

## Pair it

The first time, just use Windows **Settings → Bluetooth → Add device** and pick `Pong-Paddles-P12`.
After that it reconnects by itself.

**To pair it again, or with another PC:**

1. Turn one paddle all the way clockwise and the other all the way counter-clockwise.
2. Hold **both fire buttons for 5 seconds**, until the LED flashes quickly.
3. Remove `Pong-Paddles-P12` from Windows if it's still listed, then add it again.

| Blue LED | Meaning |
|---|---|
| Slow blink | Waiting for a PC |
| On | Connected |
| Quick flashes | Pairing cleared, restarting |

## Use it in Pong Party Pack

In each player's **Controls**, choose either movement direction and turn that player's paddle. Then
set **Action** with the fire button. If the paddle moves the wrong way, turn on **Invert**.

## Change the code

The project uses [PlatformIO](https://platformio.org/install/ide?install=vscode), an extension for
VS Code. Install it, open this `paddles` folder in VS Code, and use PlatformIO's **Upload** button.
Unlike the browser method, this keeps the pairing.

Leave the library versions in `platformio.ini` as they are unless you're ready to fix build errors:
newer ones don't work together. The comments there say why.
