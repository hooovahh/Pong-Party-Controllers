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
