"""Measure the authorised w24 packet and write the private drawing book."""
import argparse
import hashlib
import io
import json
import os
from tempfile import TemporaryFile
import zlib
from pathlib import Path
from struct import pack

import numpy as np

from anatomy import Ink
from body import collisions, large_bones
from extremities import details
from face import head
from shade import cheek_return, forehead, rib_back
from survey import SOURCE, exposures, field, loose_hands, negative, require, study


def measure(key, image):
    ink = Ink(key, field(image))
    large_bones(ink)
    collisions(ink)
    details(ink)
    head(ink)
    del ink.labels
    cheek_return(ink)
    forehead(ink)
    rib_back(ink)
    return ink.features


def word(n):
    return pack("<H", n)


def points(vertices):
    q = np.rint(np.array(vertices)*64)
    require(np.isfinite(q).all() and q.min() >= -32768 and q.max() <= 32767,
            "Knot outside the camera")
    return q.astype("<i2").tobytes()


def encode(key, parts):
    stream = io.BytesIO()
    stream.write(word(key)+word(len(parts)))
    for name, part in parts.items():
        encoded = name.encode("ascii")
        stream.write(word(len(encoded))+encoded+word(1+len(part.holes)))
        for line in [part.vertices]+part.holes:
            stream.write(word(len(line))+points(line))
    return stream.getvalue()


def collect(packet, spool):
    images, rows = negative(packet)
    try:
        samples = exposures(images, rows)
        keys = sorted({row["key"] for row in samples})
        lengths = {}
        for key in keys:
            image = study(images, samples, key)
            if key == 6130:
                loose_hands(images, samples, {key:image})
            lengths[key] = spool.write(zlib.compress(image, level=1))
    finally:
        images.close()
    spool.seek(0)
    return samples, lengths


def rebuild(packet, dest):
    base = Path(__file__).resolve().parents[4]
    require(not dest.resolve().is_relative_to(base), "Keep measurements private")
    dest.mkdir(mode=0o700, parents=False, exist_ok=True)
    out = dest/"bones.bin"
    inventory = dest/"inventory.json"
    require(not out.exists() and not inventory.exists(), "Use a fresh study directory")
    with TemporaryFile(prefix="w24-studies-") as spool:
        samples, lengths = collect(packet, spool)
        data, readings = make_book(samples, lengths, spool)
    seal = 14695981039346656037
    for value in data:
        seal = (seal ^ value) * 1099511628211 & 0xffffffffffffffff
    digest = hashlib.sha256(data).hexdigest()
    summary = dict(edition=SOURCE, sha256=digest, seal=f"{seal:016x}",
                   grid=[488, 360], units="camera pixels, top left, positive y down",
                   samples=samples, poses=readings)
    with inventory.open("x") as f:
        json.dump(summary, f, separators=(",", ":"), allow_nan=False)
    with out.open("xb") as f:
        f.write(data)
    print(len(lengths), "poses,", len(samples), "exposures,", len(data), "bytes")
    print("SHA-256", digest, "seal", summary["seal"])


def make_book(samples, lengths, spool):
    book = io.BytesIO()
    book.write(b"LAUGH024"+word(len(samples))+word(len(lengths)))
    for row in samples:
        book.write(pack("<HHH", row["key"], row["first"], row["end"]))
        book.write(points([[row["x"], row["y"]]]))
        book.write(points(row["hands"]))
    readings = {}
    for key, size in lengths.items():
        image = np.frombuffer(zlib.decompress(spool.read(size)), np.uint8).reshape(360,488)
        parts = measure(key, image)
        book.write(encode(key, parts))
        readings[key] = [p.report() for p in parts.values()]
    return book.getvalue(), readings


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    os.umask(0o077)
    rebuild(args.packet, args.out)
