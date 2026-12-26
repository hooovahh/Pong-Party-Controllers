# Pong Party Controllers

Two wireless knob controllers for paddle games, each built around one cheap ESP32 board. Each one
seats **two players** and pairs with a PC like any Bluetooth gamepad: no dongle, no driver, no
software to install.

They were made for [Pong Party Pack](https://hooovahh.itch.io/pong-party-pack), a free collection of
paddle and ball games for up to four players.

| Paddles | Spinners |
|---|---|
| ![Two Atari 2600 paddles](paddles/images/paddles.jpg) | ![Two 3D-printed spinner controllers joined by a yellow network cable](spinners/images/above.jpg) |

## Which one?

| | **[Paddles](paddles/)** | **[Spinners](spinners/)** |
|---|---|---|
| Knobs | A pair of real Atari 2600 paddles | Two rotary encoders in your own cases |
| Turning | Stops at each end | Never stops |
| Buttons for each player | Fire | Action, and pressing the knob |
| Works with | Most games that read a joystick axis | Pong Party Pack, or a game you adapt (its axis wraps round) |
| You need to | Add a ground wire inside each paddle, and build a small op-amp circuit | Wire up two encoders and two switches, and 3D print two cases |
| Best for | The original feel | Circular games, or if you don't have paddles |

They don't depend on each other. Pick one, open its folder, and everything you need is there. Build
both and four people can play.

## What can you play with them?

- **[Pong Party Pack](https://hooovahh.itch.io/pong-party-pack)** (both controllers). The free game
  they were made for. Build both and four people get a knob each.
- **Atari 2600 emulators** (paddles). In [Stella](https://stella-emu.github.io/), map each knob to a
  paddle in the input settings and play Breakout, Kaboom! or Warlords with the real thing in your
  hand.
- **Arcade paddle games in [MAME](https://www.mamedev.org/)** (paddles). Games whose knob stopped at
  each end, such as Super Breakout and Warlords. Assign the knob as the game's analog paddle control.
- **Arcade spinner games in MAME** (spinners, **with a firmware change**). Tempest and Arkanoid are
  natural fits for a knob that never stops, but MAME expects a spinner to move like a mouse. This
  firmware reports the knob's angle as a joystick axis, which MAME reads as a speed, so the game
  keeps turning when you stop. To use them there, change the firmware to send mouse movement.

Only Pong Party Pack has been tested so far. The emulator notes come from how Stella and MAME read
their controls, so if you try one, let me know how it goes.

## Tested with

Windows 10, and 30-pin ESP32 DevKit boards (ESP-WROOM-32). Other systems that support Bluetooth LE
gamepads may well work, but haven't been tried. Newer chips such as the ESP32-S3 and ESP32-C3 need
changes to the code.

## License

The firmware and instructions are under the [MIT license](LICENSE): use, change and share them,
and keep the copyright notice. They come with no warranty and no promise of support. The firmware is
built on [other people's work](THIRD-PARTY.md).

The cases are based on other people's designs, so the MIT license doesn't cover them:

- **Paddle box:** included, under [CC BY-NC-SA 4.0](paddles/case/README.md) (not for commercial use).
- **Spinner cases:** linked in the [spinner guide](spinners/README.md#the-case), not included.

---

Made by **Hooovahh** ([hooovahh.com](https://hooovahh.com)). AI Assisted.
Not affiliated with or endorsed by Atari.
