# OpenCV Theremin

A webcam instrument written in C++ with OpenCV for hand tracking and SDL2 for sound and the camera preview.

## Build

On Ubuntu or Debian, run

```sh
sudo apt install build-essential cmake libopencv-dev libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Play

Run `./build/theremin` for the default webcam or `./build/theremin --camera 1` for a second camera.

Keep the camera still and your hands out of view for the first two seconds. In the mirrored preview, raise your fingertip in the left box to increase pitch (110–880 Hz). Raise your fingertip in the right box to increase volume. Move either hand out of its box to mute.

Tracking uses changes from the initial background. If the camera or lighting changes, lower your hands and press **R** to recalibrate. Press **Q** or **Esc** to quit.
