"""Build a private, synchronous desk print from the actual two movies.

The first panel holds each supplied drawing until the next exposure.
The last panel shows the 60 Hz print. In the difference panel only,
use the paper/ink levels as an inspection aid. Bright grass or an
in-between will also leave a trace. Do not register away the difference.
"""
import argparse
import csv
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np
from survey import FIRST, END, W, H, original

FF = ["ffmpeg", "-v", "error", "-nostdin", "-n", "-xerror", "-threads", "1",
      "-filter_threads", "1", "-filter_complex_threads", "1"]
COUNT = 651


def decode(movie, path):
    sp.run(FF + ["-i", movie, "-an", "-vf", "scale=488:360:flags=area,format=bgr24",
                 "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", path],
           timeout=140, check=True)
    if path.stat().st_size != W*H*3*COUNT:
        raise ValueError("Wrong movie extent")


def one(f):
    return np.frombuffer(f.read(W*H*3), np.uint8).reshape(H, W, 3)


def label(f, title):
    titlebar = np.full((26, W, 3), (35, 22, 18), np.uint8)
    cv.putText(titlebar, title, (9, 18), cv.FONT_HERSHEY_SIMPLEX,
               .52, (215, 240, 249), 1, cv.LINE_AA)
    return np.vstack((titlebar, f))


def comparison(packet, prior, candidate, out):
    if out.exists():
        raise ValueError("Use a new private comparison name")
    with (packet / "timeline.csv").open() as f:
        drawings = [int(row["source_drawing"]) for row in csv.DictReader(f)
                    if row["ownership"] == "owned"
                    for _ in range(int(row["film_start"]), int(row["film_stop"]))]
    if len(drawings) != COUNT or (drawings[0], drawings[-1]) != (FIRST, END-1):
        raise ValueError("Incomplete w20 time map")
    with TemporaryDirectory() as temp:
        directory = Path(temp)
        negative = original(packet, directory)
        a, b = directory / "earlier", directory / "print"
        decode(prior, a)
        decode(candidate, b)
        cmd = FF + ["-f", "rawvideo", "-pix_fmt", "bgr24", "-s", "1464x772",
                    "-framerate", "60", "-i", "pipe:0", "-an", "-vf",
                    "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
                    "-c:v", "libx264", "-threads:v", "1", "-preset", "veryfast",
                    "-tune", "zerolatency", "-x264-params", "sync-lookahead=0:rc-lookahead=0:ref=1",
                    "-crf", "14", "-bf", "0", "-color_range", "tv", "-colorspace",
                    "bt709", "-color_trc", "bt709", "-color_primaries", "bt709",
                    "-video_track_timescale", "60000", out]
        with a.open("rb") as old, b.open("rb") as new, sp.Popen(cmd, stdin=sp.PIPE) as enc:
            for n, d in enumerate(drawings):
                src = negative[d-FIRST]
                ref = cv.cvtColor(src, cv.COLOR_GRAY2BGR)
                early, final = one(old), one(new)
                mix = cv.addWeighted(ref, .5, final, .5, 0)
                pale = src > 152
                bone = cv.cvtColor(final, cv.COLOR_BGR2GRAY) > 161
                delta = np.full_like(final, (35, 22, 18))
                delta[pale & ~bone] = (47, 158, 253)
                delta[bone & ~pale] = (231, 222, 25)
                delta[pale & bone] = (184, 178, 174)
                # Keep only one row of panels in memory during encoding.
                top = np.hstack((label(ref, f"Original   {d}"), label(early, "Earlier colour"),
                                 label(final, f"w20     {12197+n}   /   60 Hz")))
                enc.stdin.write(memoryview(top))
                del top
                grey = cv.cvtColor(cv.cvtColor(final, cv.COLOR_BGR2GRAY), cv.COLOR_GRAY2BGR)
                bottom = np.hstack((label(mix, "Original and w20    50/50"),
                                    label(delta, "Pale area     orange original    cyan w20"),
                                    label(grey, "Printed luminance")))
                enc.stdin.write(memoryview(bottom))
                del bottom
            enc.stdin.close()
            if enc.wait(timeout=30):
                raise ValueError("Incomplete desk print")
    sp.run(FF + ["-i", out, "-f", "null", "-"], check=True, timeout=90)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("packet", "prior", "candidate", "out"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    comparison(args.packet, args.prior, args.candidate, args.out)
