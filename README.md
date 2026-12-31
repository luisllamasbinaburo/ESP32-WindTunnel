# ESP32-WindTunnel

Watch alternating vortices peel away from a cylinder, then tilt a wing across the stream.

<p align="center"><img src="docs/images/demo.gif" width="480" alt="Wind Tunnel running in the desktop simulator"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-orange)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-E8622A)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![Apache 2.0](https://img.shields.io/badge/license-Apache%202.0-green)

**Using a StickS3?** [ESP32-StickS3Lab](https://github.com/luisllamasbinaburo/ESP32-StickS3Lab) includes the optimized StickS3 version of WindTunnel, six other scenes and on-device benchmarks. This standalone sketch targets the M5StickC Plus.

## Controls

| Action | M5StickC Plus | Windows |
|---|---|---|
| Change obstacle | Tap A | Z |
| Vorticity, speed or pressure | Tap B | X |
| Change input | Tilt | Arrow keys |
| Pause or resume | Hold A | Space |
| Toggle timing and memory | Hold B | — |

Rotate the wing, car or plate with left and right tilt. The circular obstacle is rotationally symmetric. Hold the device in a comfortable starting position at boot. The first valid accelerometer reading defines neutral.

## How it works

A 100 × 52 D2Q9 lattice stores nine populations per site in fixed-point form. A BGK collision step relaxes them towards local equilibrium. An in-place link swap streams populations, with bounce-back at solid cells, periodic top and bottom, a fixed inlet and a copied outlet. The 93,600-byte lattice is split into four allocations. A small initial perturbation seeds the wake.

The display interpolates signed curl, speed relative to a reference, or density change as a pressure proxy. The dots follow the computed velocity. Allow the wake to develop after switching shapes. The preview starts after 1,520 solver steps. This coarse, low-Mach model is qualitative. The angle changes the solid mask without modelling moving-wall velocity.

![Wind Tunnel detail](docs/images/scene.png)

## Hardware

| Board | Display | Status |
|---|---|---|
| M5StickC Plus | 240 × 135 landscape | Compiled, awaiting hardware test |

The sketch runs offline. The main task advances the scene. The two cores then render separate halves of a 64,800-byte RGB565 frame. The main task waits for both halves before pushing the image to the display. Hold B to see instantaneous FPS, update time (S) and render time (R) in milliseconds, and free heap in KiB. Display transfer is outside the render timer.

## Arduino IDE

1. Add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` in **Preferences → Additional Boards Manager URLs**.
2. Install **esp32 by Espressif Systems** in Boards Manager. The verified build uses 4.0.0.
3. Install **M5Unified** and **M5GFX** in Library Manager. Both were compiled at 0.3.1.
4. Open [WindTunnel.ino](WindTunnel/WindTunnel.ino), select **Tools → Board → esp32 → M5StickCPlus**, choose the port and upload.

~~~sh
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus WindTunnel
~~~

## Simulator and checks

The [simulation](WindTunnel/Scene.h) and [drawing code](WindTunnel/Engine.h) are shared with the board. The Arduino sketch controls brightness, timing and input smoothing. See [Tour.h](tools/simulator/Tour.h) for the scripted inputs. The GIF shows eight seconds at 20 FPS on the desktop. Hardware speed has not been measured.

~~~powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/Release/WindTunnel.exe
~~~

The check changes all four bodies and verifies bounded density and downstream cross-flow. A separate test checks the frame buffer guard values and verifies that the rendered sequence changes.

Run [make_images.ps1](tools/simulator/make_images.ps1) with CMake, a C++17 compiler and ImageMagick 7 on PATH to regenerate the GIF and PNG.

## License

Made by [Luis Llamas](https://www.luisllamas.es) · [Apache 2.0](LICENSE)
