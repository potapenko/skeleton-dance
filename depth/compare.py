"""Prepare synchronized four-panel viewing evidence from the three actual editions."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import os
import sys
from tempfile import TemporaryDirectory

for name in ("VECLIB_MAXIMUM_THREADS", "OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[name] = "1"

import numpy as np
from projection import ROOT
from assembly import Piece, check_samples, encode_part, join
from history import latest
from media import CPU, LOCAL, compute, packets, sha, uncached
from reference import check_packet, decode_reference
from units import DEFAULT, Plan, outside, read, require, within, write
from windows import select_windows

FRAME = 488 * 360
SIZE = (976, 720)


def pictures(folder, unit, target):
    directory = within(folder, unit.name)
    movie, manifest = within(directory, "picture.mp4"), read(within(directory, "render.json"))
    require(manifest["assignment"] == unit.contract() and not manifest["rehearsal"]
            and sha(movie) == manifest["candidate"], "Changed input to comparison")
    with uncached(target.open("xb")) as output:
        compute(CPU + LOCAL + [movie, "-map", "0:v:0", "-an", "-vf",
                "scale=488:360:in_color_matrix=bt709:out_color_matrix=bt709:flags=area,format=yuv420p",
                "-threads:v", "1", "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"],
                210, stdout=output, small=True)
    require(target.stat().st_size == unit.length * FRAME * 3 // 2, "Wrong panel length")
    return manifest


def panel(source, prior, current, stream, reference):
    """Transmission range is limited for all four panels, including the overlay."""
    for i, shape in enumerate(((360, 488), (180, 244), (180, 244))):
        size = shape[0] * shape[1]
        a, b = (np.frombuffer(f.read(size), "u1").reshape(shape) for f in (prior, current))
        original = source if i == 0 else np.full(shape, 128, "u1")
        overlay = ((original.astype("u2") + b + 1) >> 1).astype("u1")
        page = np.block([[original, a], [overlay, b]])
        stream.write(page.tobytes())
        if i == 0:
            sums = page.reshape(90, 8, 122, 8).sum(axis=(1, 3), dtype=np.uint32)
            reference.write(((sums + 32) // 64).astype("u1").tobytes())


def compare(plan, unit, packages, colour, depth, destination):
    proof = read(within(latest(within(packages, unit.name)), "proof.json"))
    packet = outside(Path(proof["packet"]["folder"]))
    info = check_packet(plan, unit, packet, decoded=False)
    first, end = info["window"]["context"]
    require(not destination.exists(), "Keep earlier comparisons")
    with TemporaryDirectory(dir=destination.parent) as path:
        work = Path(path)
        photo = work / "source.y"
        decode_reference(packet / "original.mkv", photo)
        require(sha(photo) == info["planes"] and photo.stat().st_size == FRAME * (end-first),
                "Unregistered source drawing")
        left, right = work / "colour.yuv", work / "depth.yuv"
        earlier = pictures(colour, unit, left)
        candidate = pictures(depth, unit, right)
        require(earlier["candidate"] == candidate["colour"] and
                earlier["before"] == candidate["before"] == proof["candidate"],
                "The two editions must have the same source drawing")
        parts = []
        with ExitStack() as handles:
            original, old, new = [handles.enter_context(file.open("rb")) for file in (photo, left, right)]
            reference = handles.enter_context((work / "signal.y").open("xb"))
            drawing = -1
            for start in range(unit.start, unit.end, 60):
                stop = min(start + 60, unit.end)
                with TemporaryDirectory(dir=work) as tmp:
                    raw = Path(tmp) / "page.yuv"
                    with uncached(raw.open("xb")) as out:
                        for slot in range(start, stop):
                            pose = plan.drawing(slot)
                            if pose != drawing:
                                drawing = pose
                                original.seek((pose - first) * FRAME)
                                x = np.frombuffer(original.read(FRAME), "u1").reshape(360, 488)
                                camera = (16 + (219 * x.astype("u2") + 127) // 255).astype("u1")
                            panel(camera, old, new, out, reference)
                    block = work / f"panel-{start}.mp4"
                    encode_part(raw, block, SIZE)
                parts.append(Piece(start, stop, block))
        ready = work / "ready"
        ready.mkdir(mode=0o700)
        movie = ready / "comparison.mp4"
        signal = join(parts, unit.start, unit.end, movie, work)
        worst = check_samples(work / "signal.y", signal, unit.length)
        write(ready / "comparison.json", dict(slots=[unit.start, unit.end], picture=sha(movie),
              original=info["planes"], earlier=earlier["candidate"], current=candidate["candidate"],
              worst=worst))
        ready.rename(destination)
        print(unit.name, unit.length, "paired frames", worst, flush=True)


def assemble(plan, folder, prints, output):
    require(not output.exists() and output.suffix == ".mp4", "Choose a fresh comparison movie")
    parts = []
    for key, unit in plan.units.items():
        location = within(folder, key)
        movie = within(location, "comparison.mp4")
        manifest = read(within(location, "comparison.json"))
        require(sha(movie) == manifest["picture"] and manifest["slots"] == [unit.start, unit.end]
                and manifest["current"] == sha(within(prints, key + "/picture.mp4"))
                and 0 <= manifest["worst"] <= 2.7, "Stale or incomplete comparison " + key)
        parts.append(Piece(unit.start, unit.end, movie))
    with TemporaryDirectory(dir=output.parent) as tmp:
        work = Path(tmp)
        result = work / "comparison.mp4"
        join(parts, 0, plan.data["frames"], result, work)
        entries = packets(result, "v:0")
        require(len(entries) == plan.data["frames"] and
                all(q["pts"] == q["dts"] == k*1000 and q["duration"] == 1000
                    for k, q in enumerate(entries)), "Bad comparison clock")
        os.link(result, output)
        print(len(entries), "verified comparison frames", sha(output))


def main():
    sys.path.insert(0, str(ROOT))
    from serial import reserve, wait_seconds
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--wait", type=wait_seconds, default=145)
    cli.add_argument("--source", type=Path, required=True)
    cli.add_argument("--prints", type=Path, required=True)
    cli.add_argument("--panels", type=Path, required=True)
    mode = cli.add_subparsers(dest="action", required=True)
    pair = mode.add_parser("pair")
    pair.add_argument("window")
    pair.add_argument("--colour", type=Path, required=True)
    pair.add_argument("--packages", type=Path, required=True)
    bind = mode.add_parser("assemble")
    bind.add_argument("--out", required=True, type=Path)
    args = cli.parse_args()
    with reserve(args.wait):
        plan = select_windows(Plan(DEFAULT, args.source))
        folder, prints = outside(args.panels), outside(args.prints)
        if args.action == "pair":
            require(args.window in plan.window_rows, "Unknown film window")
            compare(plan, plan.get(args.window), outside(args.packages), outside(args.colour),
                    prints, within(folder, args.window))
        else:
            require(not args.out.is_symlink(), "No indirect output")
            assemble(plan, folder, prints, outside(args.out))


if __name__ == "__main__":
    os.umask(0o077)
    try:
        main()
    except (ValueError, RuntimeError, OSError, TimeoutError, MemoryError) as error:
        raise SystemExit(str(error))
