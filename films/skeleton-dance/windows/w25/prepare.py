"""Fit small control-point corrections to registered drawings in the private packet."""

import argparse
from collections import defaultdict
import hashlib
import os
from pathlib import Path
import shlex
import struct
import subprocess as sp
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
ROOT = Path(__file__).resolve().parent
SOURCE = "139a3589587abd99696b65b83a8811f8d43983a1ed410384b95e5d530531e81b"
PLANES = "66bdd7215440d064714f9abe25a506b610094bdab76ab6a832ebc1ab31cae59a"


def negative(packet, handle):
    # The temporary file holds this clip only. Sample one pose at a time.
    path = packet / "original.mkv"
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != SOURCE:
            raise ValueError("Use the verified w25 packet")
    sp.run([
        "ffmpeg", "-nostdin", "-v", "error", "-xerror", "-threads", "1",
        "-filter_threads", "1", "-filter_complex_threads", "1",
        "-protocol_whitelist", "file", "-i", path, "-an", "-vf", "format=gray",
        "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "-"
    ], stdout=handle, check=True, timeout=35)
    handle.seek(0)
    if hashlib.file_digest(handle, "sha256").hexdigest() != PLANES:
        raise ValueError("The camera drawings have changed")
    def read(i):
        handle.seek((12 + i) * 488 * 360)
        return np.frombuffer(handle.read(488 * 360), np.uint8).reshape(360, 488)
    return read


def instrument(directory):
    binary = Path(directory) / "fit"
    flags = sp.check_output(["pkg-config", "--libs", "--cflags", "cairo"],
                            text=True, timeout=10)
    sp.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O0", "-Wall", "-Wextra",
            "-Werror", ROOT / "fit.cpp", *shlex.split(flags), "-o", binary],
           check=True, timeout=60)
    return binary


def read_guide(binary):
    tags, knots = defaultdict(list), defaultdict(list)
    lines = sp.check_output([binary, "knots"], timeout=20, text=True)
    for line in lines.splitlines():
        values = line.split()
        k = int(values[0])
        if k >= 0:
            n = k
            tags[int(values[1])].append(k - 6277)
        else:
            knots[n].append((-k, np.array(values[1:], dtype=float).reshape(-1, 2)))
    return tags, knots


def drawings(binary, keys):
    with sp.Popen([binary, "draw"], stdin=sp.PIPE, stdout=sp.PIPE) as job:
        for i in keys:
            job.stdin.write(f"{i}\n".encode("ascii"))
            job.stdin.flush()
            data = job.stdout.read(976 * 720 * 4)
            bgra = np.frombuffer(data, np.uint8).reshape(720, 976, 4)
            yield cv.resize(bgra[:, :, :3], (488, 360), interpolation=cv.INTER_AREA)
        job.stdin.close()
        if job.wait(timeout=15):
            raise RuntimeError("Unlit projection failed")


def flow(source, paper):
    # Measure local shifts around the ink. Blank areas of the set
    # exert no force. This field is never saved or projected.
    ink = cv.cvtColor(paper, cv.COLOR_BGR2GRAY)
    marked = (np.abs(ink.astype(np.int16) - 128) > 32).astype(np.float32)
    weight = np.minimum(cv.GaussianBlur(marked, (0, 0), 4) * 3.5, 1.)
    a = ((ink.astype(np.float32) - 128) * 1.08 + 128).clip(0, 255).astype(np.uint8)
    b = ((source.astype(np.float32) - 128) * 1.35 * weight + 128).clip(0, 255).astype(np.uint8)
    a = cv.GaussianBlur(a, (3, 3), .8)
    b = cv.GaussianBlur(b, (3, 3), .47)
    common = cv.calcOpticalFlowFarneback(a, b, None, .5, 3, 25, 5, 5, 1.15, 0)
    detail = cv.calcOpticalFlowFarneback(a, b, common.copy(), .5, 1, 11, 4, 5, 1.2,
                                         cv.OPTFLOW_USE_INITIAL_FLOW)
    d = cv.GaussianBlur(common, (0, 0), 2.3)
    e = cv.GaussianBlur(detail - common, (0, 0), 1.9)
    correction = d + .68 * np.clip(e, -2.8, 2.8)
    cap = np.minimum(1., 5. / (.01 + np.linalg.norm(correction, axis=2)))
    return correction * cap[:, :, None]


def fit(parts, field):
    # Endpoints retain the shared joint displacement. Fit the two
    # handles of each cubic to the observed shifts along its arc.
    coords = np.vstack([q for part, q in parts])
    starts = []
    offset = 0
    for part, q in parts:
        starts.extend(range(offset, offset + len(q) - 1, 3))
        offset += len(q)
    indices = np.array(starts, dtype=np.int32)[:, None] + np.arange(4)
    t = np.linspace(0., 1., 14)
    s = 1 - t
    bernstein = np.transpose([s**3, 3*t*s*s, 3*t*t*s, t**3])

    def sample(positions):
        return cv.remap(field, (positions - .5).astype("f"), None, cv.INTER_LINEAR,
                        borderMode=cv.BORDER_REPLICATE)

    moved = sample(bernstein @ coords[indices])
    delta = sample(coords[:, None])[:, 0]
    ends = bernstein[:, [0, 3]] @ delta[indices[:, [0, 3]]]
    free = np.linalg.pinv(bernstein[:, 1:3]) @ (moved - ends)
    linear = (delta[indices[:, 0], None] * np.array([.667, .333])[None, :, None]
              + delta[indices[:, 3], None] * np.array([.333, .667])[None, :, None])
    delta[indices[:, 1:3]] = linear + np.clip((free - linear) * .87, -5, 5)
    for part, q in parts:
        yield part, q, delta[:len(q)]
        delta = delta[len(q):]


def prepare(packet, binary, clip):
    tags, curves = read_guide(binary)
    read = negative(packet, clip)
    grouped, pieces = defaultdict(list), []
    for i, art in zip(curves, drawings(binary, curves), strict=True):
        sample = np.stack([read(j) for j in tags[i]])
        source = np.median(sample, axis=0).astype(np.uint8) if len(sample) > 1 else sample[0]
        field = flow(source, art)
        for part, q, delta in fit(curves[i], field):
            signature = part, q.round(3).tobytes()
            grouped[signature].append(delta)
            pieces.append((i, part, signature, delta))
    book = bytearray(b"BOWGUIDE")
    for i, part, signature, delta in pieces:
        # Do not move a held feature because a different limb passed it.
        common = grouped[signature]
        v = np.median(common, axis=0) if len(common) > 1 else delta
        factor = .91
        if 170 <= part <= 195 and i >= 6314:
            factor = 0
        if 118 <= part <= 129 and 6301 <= i <= 6314:
            factor = 0
        if 100 <= part < 170 and i >= 6314:
            factor = .72
        if 700 <= part < 710:
            factor = .77
        corr = np.rint(v * factor * 16).clip(-110, 110).astype("i1")
        book.extend(struct.pack("<HHH", i, part, len(v)))
        book.extend(corr.tobytes())
    return book


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    os.umask(0o077)
    if args.out.resolve().is_relative_to(ROOT.parents[3]):
        raise ValueError("Keep the measurements private, outside Git")
    with TemporaryDirectory(prefix="w25-fit-") as directory:
        binary = instrument(directory)
        with (Path(directory) / "clip.y").open("x+b") as clip:
            book = prepare(args.packet, binary, clip)
    with args.out.open("xb") as f:
        f.write(book)
    print("Bow measurements", hashlib.sha256(book).hexdigest())


if __name__ == "__main__":
    main()
