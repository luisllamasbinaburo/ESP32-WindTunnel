# Wind Tunnel simulator

Build from the [project root](../../README.md#simulator-and-checks) with CMake and a C++17 compiler. The Windows target WindTunnel.exe maps the arrow keys to tilt, Z and X to buttons A and B, Space to pause and Escape to quit.

The preview target follows [Tour.h](Tour.h) and draws both halves of each frame in sequence. It advances two 25 ms steps per exported frame. The checks target exercises the scene independently.

~~~powershell
./build/Release/preview.exe build/frames
./tools/simulator/encode.ps1
~~~

Run those commands from the repository root with ImageMagick on PATH. The output files are docs/images/demo.gif and docs/images/scene.png.
