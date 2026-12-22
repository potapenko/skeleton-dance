"""Check the clock, material openings and falloff on the encoded passage."""
import argparse
import csv
from pathlib import Path
import subprocess
from hashlib import sha256

from camera import cv, np, runs, need


def samples(movie):
    command = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-i", movie, "-map", "0:v:0", "-an", "-vf",
               "scale=488:360:flags=area,format=bgr24", "-fps_mode", "passthrough",
               "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    size = 488 * 360 * 3
    with subprocess.Popen(command, stdout=subprocess.PIPE) as stream:
        for n in range(583):
            data = stream.stdout.read(size)
            need(len(data) == size, f"Short decode at {13486+n}")
            yield n, np.frombuffer(data, np.uint8).reshape((360, 488, 3))
        need(not stream.stdout.read(1) and not stream.wait(timeout=10), "Extra picture")


def inspect(movie, packet):
    with (packet / "timeline.csv").open() as stream:
        time = {n: int(row["source_drawing"]) for row in csv.DictReader(stream)
                if row["ownership"] == "owned"
                for n in range(int(row["film_start"]), int(row["film_stop"]))}
    need(sorted(time) == list(range(13486, 14069)), "Wrong camera clock")
    frames, cage, grip, feet, floor, slopes = [], [], [], [], [], []
    for n, image in samples(movie):
        y = cv.cvtColor(image, cv.COLOR_BGR2GRAY)
        k = n+13486
        if time[k] in (5401, 5402, 5403, 5404, 5405):
            # The grass between the tall legs continues to the set.
            grip.append((int((y[231:249, 258:264] > 155).sum()), k))
        if n >= 90:
            # The seven dark spaces are individually readable at mid-height
            # even when the upper edge is covered by the far mallet.
            rows = [runs(y[j, 325:402] > 106) for j in range(260, 271)]
            cage.append((sum(len(a) == 8 for a in rows), k))
            feet.append((int((y[300:338, 427:488] > 132).sum()), k))
            # A short horizontal profile wholly inside the lower dome.
            strip = image[218:224, 418:449].astype(float).mean(axis=0)
            slopes.append((float(np.abs(strip[4:]-strip[:-4]).max()), k))
        if n <= 196:
            floor.append(image[181:187, 358:364].astype(float).mean(axis=(0,1)))
        frames.append(float(y.mean()))
    print(movie.name, len(frames), "decoded. Mean luma", min(frames), max(frames))
    print("Bright material between tall legs, worst count and frame", max(grip))
    print("Rows with eight runs, lowest count and frame", min(cage))
    print("Fingers, smallest bright area and frame", min(feet))
    print("Largest four-pixel change in forehead profile", max(slopes))
    print("Largest change in held grass patch", np.ptp(floor, axis=0).max())
    return (max(grip)[0] < 15 and min(cage)[0] >= 4 and min(feet)[0] > 320
            and max(slopes)[0] < 22 and np.ptp(floor, axis=0).max() < 6)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", type=Path, required=True)
    parser.add_argument("--movie", type=Path, required=True)
    parser.add_argument("--baseline", type=Path, required=True)
    args = parser.parse_args()
    with args.baseline.open("rb") as earlier:
        h = sha256()
        for block in iter(lambda: earlier.read(1048576), b""):
            h.update(block)
    need(h.hexdigest() == "ae6c3f6b34d8e32570da9367c1dd8b9f55759020a82d8c33164a2eaa54ecfc45",
         "Restore the original colour comparison")
    need(not inspect(args.baseline, args.packet), "Earlier loss escaped the controls")
    need(inspect(args.movie, args.packet), "Revisit the indicated material on screen")
