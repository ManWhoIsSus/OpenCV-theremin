"""Exercise video decoding, tracking and synthesis together with a lossless clip."""
import array
import math
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import wave

binary, ffmpeg = sys.argv[1:]
width, height, fps = 320, 240, 24
# Left/right fingertip rows. Include stationary holds and each hand missing alone.
poses = [(None, None), (165, 150), (70, 150), (70, 65), (None, 65), (70, None)]
with tempfile.TemporaryDirectory() as tmp:
    clip = Path(tmp) / "gestures.mkv"
    wav = Path(tmp) / "song.wav"
    encode = [ffmpeg, "-v", "error", "-f", "rawvideo", "-pix_fmt", "gray",
              "-s", f"{width}x{height}", "-r", str(fps), "-i", "-",
              "-c:v", "ffv1", str(clip)]
    with subprocess.Popen(encode, stdin=subprocess.PIPE) as proc:
        for left, right in poses:
            frame = bytearray([46]) * (width * height)
            for x, y in [(70, left), (235, right)]:
                if y is None:
                    continue
                for row in range(y, y + 32):
                    pos = row * width + x
                    frame[pos:pos + 18] = bytes([192]) * 18
            proc.stdin.write(frame * fps)
        proc.stdin.close()
        if proc.wait():
            raise RuntimeError("FFmpeg could not create the fixture")
    subprocess.run([binary, "--video", clip, "--render", wav], check=True)
    with wave.open(str(wav), "rb") as recording:
        assert recording.getparams()[:4] == (1, 2, 48000, len(poses) * 48000)
        pcm = array.array("h", recording.readframes(recording.getnframes()))
        if sys.byteorder != "little":
            pcm.byteswap()
    for second, (left, right) in enumerate(poses):
        start = second * 48000 + 12000
        block = pcm[start:start + 24000]
        if left is None or right is None:
            assert max(map(abs, block)) <= 1
            continue
        hz = 2 * sum(a <= 0 < b for a, b in zip(block, block[1:]))
        rms = math.sqrt(statistics.mean(x*x for x in block))
        # Allow fingertip estimation and blur to shift the measured row slightly.
        expected_hz = 110 * 2 ** (3 * (1 - (left - 30) / 179))
        expected_rms = 12000 * (1 - (right - 30) / 179) / math.sqrt(2)
        assert abs(hz / expected_hz - 1) < 0.06, (hz, expected_hz)
        assert abs(rms / expected_rms - 1) < 0.06, (rms, expected_rms)
        print(f"segment {second}: {hz} Hz, RMS {rms:.0f}")
