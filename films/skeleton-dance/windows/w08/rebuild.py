"""Rebuild private w08 vector controls offline from the intact assignment."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

import cv2 as cv
import numpy as np

import measurements as scene


PACKET = "405fcb34b614cf4e27d9a9489d1beb74b223f9a5d3154537338f50c7bd3be6ec"
EXPECTED = "cfa88f2a68ad2edb6ef722b35f2da328f8152c67a9e4928b510a9e819d038e77"


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def write_u(dst, *numbers):
    dst.write(struct.pack('<'+'H'*len(numbers), *numbers))


def signed(dst, values):
    data = np.rint(np.asarray(values)*48)
    if not np.isfinite(data).all() or abs(data).max() >= 32768:
        raise ValueError("Coordinate outside the book")
    dst.write(data.astype('<i2').tobytes())


def write_paths(dst, items):
    total = sum(len(ps) for _, ps in items)
    write_u(dst, total)
    for k, ps in items:
        for p in ps:
            write_u(dst, k, len(p))
            signed(dst, p)


def save_curves(cast, scenes, dest):
    temp = dest.with_suffix('.building')
    keys = {name:i+1 for i, name in enumerate(cast)}
    with temp.open('wb') as dst:
        dst.write(b'FR08')
        write_u(dst, len(keys))
        for (_, f), pieces in cast.items():
            centre = scene.motion_point(pieces)
            write_u(dst, f, scene.THROAT.get(f, 0))
            signed(dst, centre)
            write_paths(dst, pieces)
        for who, spray, paint in scenes.values():
            write_u(dst, *(keys.get(i, 0) for i in who))
            write_paths(dst, [(3, spray), (4, paint)])
    raw = temp.read_bytes()
    h = 14695981039346656037
    for b in raw:
        h = ((h^b)*1099511628211)&((1<<64)-1)
    print(len(raw), hex(h), hashlib.sha256(raw).hexdigest(), flush=True)
    temp.replace(dest)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--packet", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    args = p.parse_args()
    original = args.packet / "original.mkv"
    if sha(original) != PACKET:
        raise SystemExit("Use the verified w08 original")
    root = Path(__file__).resolve().parents[4]
    if args.out.resolve().is_relative_to(root):
        raise SystemExit("Keep drawings outside the source checkout")
    args.out.mkdir(parents=True, exist_ok=True)
    destination = args.out / "answer.curves"
    if destination.exists():
        if sha(destination) == EXPECTED:
            print("Verified", destination)
            return
        raise SystemExit("Use a new destination and retain the previous measurement")
    cv.setNumThreads(1)
    cv.ocl.setUseOpenCL(False)
    with tempfile.TemporaryDirectory(prefix="w08-", dir=args.out) as tmp:
        negative = Path(tmp) / "camera.y"
        subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-xerror", "-threads", "1",
                        "-filter_threads", "1", "-filter_complex_threads", "1",
                        "-protocol_whitelist", "file", "-i", original, "-fps_mode", "passthrough",
                        "-pix_fmt", "gray", "-threads", "1", "-f", "rawvideo", negative],
                       check = True, timeout = 60)
        if negative.stat().st_size != 284 * 360 * 488:
            raise SystemExit("Short negative")
        scene.orig = np.memmap(negative, "uint8", "r", shape=(284, 360, 488))
        plate = scene.ground(scene.backdrop())
        cast, scenes = scene.collect(plate)
        part = Path(tmp) / destination.name
        save_curves(cast, scenes, part)
        del scene.orig
        if sha(part) != EXPECTED:
            raise SystemExit("Measurements differ. Check the camera and pinned package versions.")
        part.rename(destination)
    print("Rebuilt", destination)


if __name__ == "__main__":
    main()
