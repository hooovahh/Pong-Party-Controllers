# Spinners: two endless knobs as a Bluetooth gamepad

An ESP32 reads two rotary encoders, each with a button, and shows up on the PC as a Bluetooth gamepad
named **`Pong-Encoders-P34`**. The knobs never reach an end, so they suit games where a paddle goes
round and round.

- **Box 1** holds the ESP32, one encoder and one button.
- **Box 2** holds only an encoder and a button, and connects to box 1 with a network cable.

![Two spinner controllers, each with a large black knob and a red button](images/finished.jpg)

| Control | Box 1 | Box 2 |
|---|---|---|
| Knob | X axis | Y axis |
| Button (Action) | Button 1 | Button 2 |
| Pressing the knob (Back) | Button 3 | Button 4 |

## Parts

| Qty | Part | For |
|---|---|---|
| 1 | ESP32 DevKit, 30-pin (ESP-WROOM-32) | |
| 2 | Bourns PEC11R-4020F-S0024 encoder | knob and its press switch; this one turns smoothly, with no clicks |
| 2 | Microswitch or push button | Action |
| 2 | Knob to fit a 6 mm shaft | |
| 1 | CAT6A **stranded** patch cable | between the boxes |
| 8 | 10 kΩ resistor | recommended, see step 2 |
| 8 | 1 kΩ resistor | recommended |
| 4 | 10 nF ceramic capacitor ("103") | recommended |
| 4 | 100 nF ceramic capacitor ("104") | recommended |

**Tip:** buy an ESP32 *without* header pins soldered on if you can. Removing them can pull the copper
pads off the board. Ask me how I know.

## 1. Pins

| Signal | Box 1 | Box 2 |
|---|---|---|
| Encoder A | D32 | D18 |
| Encoder B | D33 | D19 |
| Button (Action) | D25 | D21 |
| Knob press (Back) | D26 | D22 |

Each signal's switch connects it to **GND** when closed. Nothing needs 5 V.

```
 PEC11R encoder:

   side with 3 pins:   A   C   B      A and B → signals     C (middle) → GND
   side with 2 pins:   1       2      either pin → signal, the other → GND
```

If the button has three terminals, use **COM** and **NO**, and leave NC empty.

![An encoder on a small piece of perfboard, with its wires soldered on](images/encoder.jpg)

## 2. The circuit

**The simple way** is to wire each signal straight to its pin. The firmware turns on the ESP32's
built-in pull-up resistors. The controller in the photos is made this way, with none of the
recommended parts, and works well. There isn't much room for them in box 1.

**The sturdier way** adds a few parts to each of the eight signals. Use it if a knob jitters or a
button misbehaves, above all with a long cable:

```
        3V3
          │
        [10 kΩ]
          │
 switch ──┴──[1 kΩ]──┬────── ESP32 pin
   │                 │
  GND            [capacitor]        10 nF for the encoders' A and B
                     │              100 nF for the buttons and knob presses
                    GND
```

Put these parts in box 1, next to the ESP32. Use the **3V3** pin, never VIN: 5 V can destroy the
ESP32's inputs.

## 3. The cable to box 2

The cable has four twisted pairs and there are four signals, so each signal shares a pair with a
ground wire. That keeps them from disturbing each other.

| Pair | Solid color wire | White/striped wire |
|---|---|---|
| Orange | Encoder A → D18 | GND |
| Green | Encoder B → D19 | GND |
| Blue | Button (Action) → D21 | GND |
| Brown | Knob press (Back) → D22 | GND |

- Connect the four striped wires to GND in both boxes.
- Clamp the cable where it enters each box, so a tug doesn't pull on the solder joints.
- A network socket in each box, as in the photos, lets you unplug the cable. If you use them, label them. **Never plug box 1 into a router, switch or PC.**

Before you plug in USB, use a meter to check that 3V3 isn't shorted to GND, and that no pin is
shorted to its neighbor.

| Box 1, with the ESP32 | Box 2 |
|---|---|
| ![Box 1 open: the ESP32, encoder, button and network socket](images/box1-inside.jpg) | ![Box 2 open: the encoder and network socket](images/box2-inside.jpg) |

## The case

The cases pictured are 3D printed from Ryan's
[Atari_2600 Paddle](https://www.printables.com/model/5394-atari_2600-paddle) on Printables. Its license
doesn't allow sharing changed versions, so the changed files aren't here. These are the changes, which
you can make for yourself in a slicer such as PrusaSlicer:

- **Box 1's top:** a slot in the side for the ESP32's USB socket.
- **Both boxes:** an opening at the end for the network socket.
- **Button:** a larger opening inside, to fit the microswitch.
- **Knob and riser:** larger openings, to fit the encoder.

They were printed in PLA with 0.2 mm layers, 4 walls and 30% infill, and supports for the top and the
button. (The button used 2 walls and 15% infill.)

![The USB slot in the side of box 1](images/usb-slot.jpg)

## Load the firmware

You need a USB cable that carries data (some only charge) and Chrome or Edge.

1. Plug the ESP32 into the PC. If no new COM port appears in Device Manager, install the driver for
   the board's USB chip, usually **CP210x** or **CH340**.
2. Download [`firmware/pong-encoders-p34.bin`](firmware/pong-encoders-p34.bin).
3. Open Espressif's [ESP Tool](https://espressif.github.io/esptool-js/) in the browser. Under
   **Program**, connect and pick the board's port.
4. Set **Flash Address** to `0x0`, choose the file, and program it.
5. Unplug the board and plug it in again. The blue LED should blink slowly.

If it won't connect, hold the board's **BOOT** button while you connect.

This also clears any saved pairing, so if you're updating a controller you've used before, remove
`Pong-Encoders-P34` from Windows' Bluetooth settings and pair it again.

## Check it

Watch it over USB at 115200 baud in any serial monitor:

```
P3 angle= 12 action=0 back=0  |  P4 angle=  0 action=0 back=0  |  conn=0
```

P3 is box 1 and P4 is box 2.

1. Turn each knob one full turn clockwise. Its angle should go **up by 96**. It counts from 0 to 143
   and starts again.
2. Press each button and each knob. Its number should be 1 while it's held.

- **Counts down instead:** swap that encoder's A and B wires.
- **Only flickers between two numbers:** A or B isn't connected.
- **A button never changes:** check the switch with a meter, then the solder joint on the ESP32.
- **No output, and only the red light is on:** the chip isn't running. The EN pin should read 3.3 V.

## Pair it

The first time, use Windows **Settings → Bluetooth → Add device** and pick `Pong-Encoders-P34`. After
that it reconnects by itself.

**To pair it again, or with another PC:** hold **both knobs pressed in for 3 seconds**, until the LED
flashes quickly. Remove `Pong-Encoders-P34` from Windows if it's still listed, then add it again.

| Blue LED | Meaning |
|---|---|
| Slow blink | Waiting for a PC |
| On | Connected |
| Quick flashes | Pairing cleared, restarting |

## Use it in Pong Party Pack

In each player's **Controls**:

1. Choose either movement direction and turn that player's knob about a third of a turn. The game
   recognizes the controller and sets **Mode** to **Endless** by itself.
2. Set **Action** with the button, and **Back** by pressing the knob.
3. Change **Move Scale** if the paddle moves too far or not far enough.

## Use it in your own game

Each axis is the knob's **angle**, and it wraps: turning past the top comes round to the bottom.

- An axis runs from -32767 to 32767 in **144 equal steps**. The encoders give 96 steps a turn, so one
  trip through the axis is a turn and a half.
- Each time you read it, take the difference from the last reading. If it's more than half the range,
  the knob wrapped, so go the short way round.
- A lost Bluetooth report does no harm, because the next one has the current angle.

To change the number of steps, see `COUNTS_PER_SWEEP` in `src/main.cpp`.

## Change the code

The project uses [PlatformIO](https://platformio.org/install/ide?install=vscode), an extension for
VS Code. Install it, open this `spinners` folder in VS Code, and use PlatformIO's **Upload** button.
Unlike the browser method, this keeps the pairing.

Leave the library versions in `platformio.ini` as they are unless you're ready to fix build errors:
newer ones don't work together. The comments there say why.
