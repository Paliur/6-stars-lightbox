# Six Stars Lightbox

A desk lamp with six 10 cm stars lit by RGBW LEDs, on a 3D-printed base. It is controlled by a knob and two buttons, or from a phone over Wi-Fi.

![Six Stars Lightbox](assets/lamp.png)

Unofficial fan project, not affiliated with Rockstar Games or Take-Two Interactive.

## Links

- 3D files: [Printables](https://www.printables.com/model/1972156-gta-wanted-level-lamp-six-stars-lightbox-rgbw-wi-f) · [MakerWorld](https://makerworld.com/en/models/3891524-gta-wanted-level-six-stars-lightbox-rgbw-wi-fi)
- Videos: [GTA mode](https://youtu.be/X62STEwX-4w) · [Effects](https://youtu.be/SY1hEA3wz2U) · [Wi-Fi control](https://youtu.be/lAeOrWdRYRU)

## Features

- GTA mode: light 0 to 6 stars, white or red, steady or blinking.
- Six effects, including a Custom effect designed on the phone, star by star.
- Wi-Fi remote control page at `http://sixstars.local`, no app or cloud.
- Per-star white calibration, from the buttons or from the phone.
- Settings survive power loss and firmware updates.

## Hardware

| Part | Qty |
| --- | --- |
| SK6812 RGBW 5050 disc, 7 LEDs, Ø 23 mm | 6 |
| ESP32-C3 Super Mini, USB-C | 1 |
| EC11 rotary encoder with push switch, 15 mm D shaft | 1 |
| Tactile push button 6 × 6 × 5 mm, through-hole | 2 |
| 28 AWG silicone wire | about 6 m |
| Self-adhesive feet Ø 10 mm | 8 |
| 5 V USB charger, 2 A or more | 1 |

The 3D files are on Printables and MakerWorld (see [Links](#links)).

## Documentation

| | EN | FR | DE | ES | IT |
| --- | --- | --- | --- | --- | --- |
| Assembly guide | [PDF](docs/assembly-guide/SixStars_Assembly_Guide_EN.pdf) | [PDF](docs/assembly-guide/SixStars_Assembly_Guide_FR.pdf) | [PDF](docs/assembly-guide/SixStars_Assembly_Guide_DE.pdf) | [PDF](docs/assembly-guide/SixStars_Assembly_Guide_ES.pdf) | [PDF](docs/assembly-guide/SixStars_Assembly_Guide_IT.pdf) |
| User manual | [PDF](docs/manual/SixStars_Manual_EN.pdf) | [PDF](docs/manual/SixStars_Manual_FR.pdf) | [PDF](docs/manual/SixStars_Manual_DE.pdf) | [PDF](docs/manual/SixStars_Manual_ES.pdf) | [PDF](docs/manual/SixStars_Manual_IT.pdf) |

## Firmware

The firmware is in [`firmware/SixStarsLightboxWiFi`](firmware/SixStarsLightboxWiFi). It needs no library.

1. Install Arduino IDE 2 and the **esp32 by Espressif Systems** board package.
2. Open `SixStarsLightboxWiFi.ino`.
3. Select **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Upload.

`NUM_STARS`, the first constant of the program, sets the number of stars.

### Pins

| ESP32-C3 pin | Connected to |
| --- | --- |
| GPIO4 | LED data (DI of star 1) |
| GPIO5, GPIO6 | Encoder A, B |
| GPIO7 | Encoder push switch |
| GPIO10 | Color button |
| GPIO3 | Mode button |

## License

- Firmware: [PolyForm Noncommercial 1.0.0](LICENSE).
- Documentation, images and 3D files: [CC BY-NC-SA 4.0](docs/LICENSE.md).

Commercial use is not allowed.
