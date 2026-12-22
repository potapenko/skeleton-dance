"""Check separated geometry, including the turnover between photographed poses."""

import argparse
import csv
from pathlib import Path
import shlex
import subprocess as sp
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def cues(packet):
    with (packet / "timeline.csv").open() as stream:
        for row in csv.DictReader(stream):
            if row["ownership"] != "owned":
                continue
            a, b = int(row["film_start"]), int(row["film_stop"])
            for n in range(a, b):
                yield n, int(row["source_drawing"]), n-a, b-a


def samples(binary, times, cast):
    with sp.Popen([binary, cast], stdin=sp.PIPE, stdout=sp.PIPE) as job:
        for cue in times:
            job.stdin.write(("%d %d %d %d\n" % cue).encode("ascii"))
            job.stdin.flush()
            buf = job.stdout.read(976 * 720 * 4)
            frame = np.frombuffer(buf, np.uint8).reshape(720, 976, 4)
            yield cue[0], cv.cvtColor(frame, cv.COLOR_BGRA2GRAY)
        job.stdin.close()
        if job.wait(timeout=20):
            raise RuntimeError("Incomplete projection")


def breaks(frame):
    # Include the ink. The hand is allowed to be occluded by the string
    # in the full image, but must stay attached in the isolated player.
    active = (np.abs(frame.astype(np.int16) - 128) > 14).astype(np.uint8)
    count, _, stats, _ = cv.connectedComponentsWithStats(active)
    if count <= 1:
        return ["empty layer"]
    smaller = sorted(stats[1:].tolist(), key=lambda row: -row[4])[1:]
    return [(x/2, y/2, area/4) for x, y, w, h, area in smaller if area > 10]


def run(binary, times):
    problems = 0
    for cast in ("player", "bow", "cat", "all"):
        checked = 0
        for n, plane in samples(binary, times, cast):
            lost = breaks(plane)
            if lost:
                print(cast, n, "detached", lost)
                problems += 1
            if cast == "all" and n >= 15801:
                # The profile has turned and both eyes are open until the cut.
                view = cv.resize(plane, (488, 360), interpolation=cv.INTER_AREA)
                line = view[301, 262:288] < 70
                if np.count_nonzero(np.diff(np.r_[False, line, False])) != 4:
                    print("Paired pupils", n)
                    problems += 1
            checked += 1
        print(cast, checked, "slots")
    if problems:
        raise ValueError(f"{problems} local findings")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--packet", required=True, type=Path)
    args = cli.parse_args()
    times = list(cues(args.packet))
    if [c[0] for c in times] != list(range(15708, 16309)):
        raise ValueError("Use the verified w25 packet")
    with TemporaryDirectory(prefix="w25-joints-") as d:
        binary = Path(d) / "continuity"
        flags = sp.check_output(["pkg-config", "--cflags", "--libs", "cairo"],
                                text=True, timeout=10)
        sp.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O2",
                Path(__file__).with_suffix(".cpp"), *shlex.split(flags), "-o", binary],
               check=True, timeout=60)
        run(binary, times)


if __name__ == "__main__":
    main()
