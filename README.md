# OpenCV Theremin

Play a continuous tone with two hands in front of a fixed camera. Raise your hand in the left on-screen box to glide from 110 to 880 Hz across three octaves. Raise your hand in the right box to turn up the volume. Taking either hand out of its box fades the tone to silence.

## Build and try the demo

On Ubuntu or Debian, install the build dependencies and run the ten-second synthetic performance with sound.

```sh
sudo apt install build-essential cmake libopencv-dev libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/theremin --demo
```

To hear the same demo on a machine without a webcam or display, export it and play the WAV in any audio player. Choose a fresh output filename for each export.

```sh
./build/theremin --demo --render demo.wav
```

## Play the instrument

1. Start `./build/theremin` for the default webcam, or select another device with `--camera 1`.
2. Face the camera and keep both playing zones clear for the first two seconds. The webcam preview is mirrored. Keep your torso centered in the gap between the boxes.
3. Reach into each box from below and point one finger up. Use your fingertip height to control pitch and volume. Hold still to sustain a note.
4. If the camera moves or the lighting changes, lower both hands and press **R** to take a fresh background. Press **Q** or **Esc** to quit.

OpenCV compares each frame with the calibrated background. In each box it tracks the upper edge of the largest changed region. Clothing, shadows, or other moving objects in a box can play the instrument too. A stationary camera, steady lighting, and a background that contrasts with your hands work best.

## Use a recording

Record at a constant frame rate with both playing zones clear in the first frame. Recorded video uses its original screen orientation. The left and right zones span approximately 5–42% and 58–95% of frame width, and both run from 12.5–87.5% of frame height.

```sh
./build/theremin --video gestures.mp4
./build/theremin --video gestures.mp4 --render performance.wav
```

The WAV contains the synthesized performance in mono 48 kHz PCM. Render mode runs offline without display or audio hardware. SDL2 handles the interactive preview and real-time audio with a phase-continuous sine oscillator and smoothed pitch and amplitude.

## Verify tracking and audio

With Python 3 and FFmpeg installed before CMake configuration, run:

```sh
ctest --test-dir build --output-on-failure
```

The integration test generates a lossless six-second recording with known foreground positions. It plays sustained gestures through the video-to-WAV path and measures frequency, loudness, and silence when either control disappears.
