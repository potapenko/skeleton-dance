"""Locate possible missing highlights and closed ink gaps on anchors or between them.

This read-only diagnostic nominates regions for inspection. It does not
move the artwork, infer which limb is nearer or sign a take.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "engine"), str(ROOT)]
from editorial import check_movie
from measure import cv, labelled, mismatch, np
from media import CPU, LOCAL, compute, sha, uncached
from reference import check_packet, decode_reference
from serial import reserve, wait_seconds
from units import DEFAULT, Plan, outside, read, require, within
from windows import neighbours, select_windows


def ridges(photo):
    """Take the weaker of two opposite flanks, over four directions."""
    require(photo.ndim == 2 and photo.dtype == np.uint8, "Expected camera luma")
    height, width = photo.shape
    padded = np.pad(photo.astype(np.int16), 3, mode="edge")

    def offset(x, y):
        return padded[3+y:3+y+height, 3+x:3+x+width]

    centre = offset(0, 0)
    crest = np.zeros_like(centre)
    groove = np.zeros_like(centre)
    for dx, dy in ((1, 0), (0, 1), (1, 1), (1, -1)):
        def flank(sign):
            taps = [offset(sign*dx*n, sign*dy*n) for n in (1, 2, 3)]
            return np.minimum.reduce(taps), np.maximum.reduce(taps)

        low1, high1 = flank(-1)
        low2, high2 = flank(1)
        # An ordinary step has contrast on only one side of the sample.
        np.maximum(crest, centre - np.maximum(low1, low2), out=crest)
        np.maximum(groove, np.minimum(high1, high2) - centre, out=groove)
    return crest, groove


def questions(photo, printed):
    """Nominate a missing bright line or a dark channel painted over."""
    require(photo.shape == printed.shape and printed.dtype == np.uint8,
            "Use the same camera grid for both images")
    crest, groove = ridges(photo)
    # Allow antialiasing within one camera pixel. Do not realign parts.
    # The thresholds describe this print's ivory against its dark field.
    near = np.ones((3, 3), np.uint8)
    high = cv.dilate(printed, near)
    missing = (photo >= 126) & (crest >= 33) & (high < 132) & (high < photo)
    fused = (photo < 135) & (groove >= 32) & (cv.erode(printed, near) > 148)
    return {"light": missing, "ink": fused}


def between(left, printed, right):
    """A mark on both printed anchors may blink off between them.

    The same test on open space finds unexpected bridges. A moving part
    can legitimately clear or occupy that space. Never use the map as
    a paint mask or infer the travel of a particular bone from it.
    """
    require(left.shape == printed.shape == right.shape and left.ndim == 2
            and left.dtype == printed.dtype == right.dtype == np.uint8,
            "Use three registered luma frames")
    near = np.ones((3, 3), np.uint8)
    light = (left >= 146) & (right >= 146) & (cv.dilate(printed, near) <= 143)
    ink = (left <= 143) & (right <= 143) & (cv.erode(printed, near) >= 146)
    return {"light": light, "ink": ink}


def regions(mask, area):
    """Resolve on the full frame before restricting the measuring area."""
    left, top, right, bottom = area
    height, width = mask.shape
    require(0 <= left < right <= width and 0 <= top < bottom <= height,
            "Measuring area outside the camera")
    part = mask[top:bottom, left:right].astype(np.uint8)
    _, _, boxes, _ = cv.connectedComponentsWithStats(part, connectivity=8)
    return sorted(((int(n), (left+int(x), top+int(y), left+int(x+w), top+int(y+h)))
                   for x, y, w, h, n in boxes[1:]), key=lambda row: (-row[0], row[1]))


def select(plan, unit, interval):
    start, stop = interval or (unit.start, unit.end)
    require(unit.start <= start < stop <= unit.end, "Interval outside the assignment")
    keys = [(plan.anchors[j], j) for j in range(unit.first, unit.stop)
            if start <= plan.anchors[j] < stop]
    require(keys, "No photographed anchor in that interval")
    return keys


def transitions(plan, unit, interval):
    """Use each intermediate slot once, including its two context anchors."""
    start, stop = interval or (unit.start, unit.end)
    require(unit.start <= start < stop <= unit.end, "Interval outside the assignment")
    cuts = {n for i, n in enumerate(plan.shot_slots) if plan.boundary(i) == "cut"}
    keys = []
    for j in range(unit.first, unit.stop-1):
        left, right = plan.anchors[j:j+2]
        if right in cuts:
            continue
        for n in range(max(start, left+1), min(stop, right)):
            keys.append((n, (left, right)))
    require(keys, "No intermediate with both anchors in the same continuous action")
    return keys


def ranked(rows, kind):
    return sorted((r for r in rows if r[0] == kind), key=lambda r: (-r[1], r[2], r[4]))


def crop_pair(photo, printed, row, following=None):
    """Show the two untouched crops before the overlay and diagnostic."""
    kind, _, n, drawing, (l, t, r, b) = row
    height, width = photo.shape
    w, h = min(width, 80), min(height, 44)
    x = max(0, min((l+r-w)//2, width-w))
    y = max(0, min((t+b-h)//2, height-h))
    crop = np.s_[y:y+h, x:x+w]
    a, c = [cv.cvtColor(im[crop], cv.COLOR_GRAY2BGR) for im in (photo, printed)]
    flags = questions(photo, printed) if following is None else between(photo, printed, following)
    chart = mismatch(flags["light"][crop], flags["ink"][crop])

    def cell(image, caption):
        large = cv.resize(image, (w*4, h*4), interpolation=cv.INTER_NEAREST)
        return labelled(large, caption)

    if following is None:
        title = f"Drawing {drawing}"
        third = cell(cv.addWeighted(a, .5, c, .5, 0), "50/50")
    else:
        title = f"Print {drawing[0]}"
        third = cell(cv.cvtColor(following[crop], cv.COLOR_GRAY2BGR), f"Print {drawing[1]}")
    return np.hstack([cell(a, f"{title}   /   crop {x}, {y}"),
                      cell(c, f"Print {n}   /   {kind}"),
                      third,
                      cell(chart, f"Light + ink   /   {l}, {t} to {r}, {b}")])


def save_review(path, image):
    require(not path.is_symlink() and path.suffix == ".png", "Choose a new private PNG")
    destination = outside(path)
    ok, data = cv.imencode(".png", image)
    require(ok, "Cannot encode the review")
    with destination.open("xb") as output:
        output.write(data)


def scan(plan, unit, folder, packet, interval, area, sheet=None, motion=False):
    keys = transitions(plan, unit, interval) if motion else select(plan, unit, interval)
    width, height = plan.data["source_grid"]
    area = area or (0, 0, width, height)
    left, top, right, bottom = area
    require(0 <= left < right <= width and 0 <= top < bottom <= height,
            "Measuring area outside the camera")
    book = check_packet(plan, unit, packet, decoded=False)
    movie = within(folder, "picture.mp4")
    proof = within(folder, "render.json")
    record = read(proof)
    require(record["assignment"] == unit.contract() and record["rehearsal"] is False
            and record["candidate"] == sha(movie), "Wrong print or registration")
    check_movie(movie, plan, unit, True)
    first, stop = neighbours(plan, unit)
    pixels = width * height
    if motion:
        a, b = keys[0][1][0], keys[-1][1][1] + 1
    else:
        a, b = keys[0][0], keys[-1][0] + 1
    rows, views = [], []
    with TemporaryDirectory(prefix="stroke-review-") as dest:
        old, new = Path(dest)/"photo.y", Path(dest)/"print.y"
        decode_reference(within(packet, "original.mkv"), old)
        require(old.stat().st_size == pixels * (stop-first) and sha(old) == book["planes"],
                "Changed photographic exposure")
        # Count from a whole second on a checked constant-rate print. Keep
        # both inputs on an eight-bit, full-range monochrome grid.
        seconds, skip = divmod(a - unit.start, 60)
        filters = (f"trim=start_frame={skip}:end_frame={skip+b-a},"
                   f"scale={width}:{height}:flags=area:in_range=tv:out_range=pc,format=gray")
        with uncached(new.open("xb")) as data:
            compute(CPU + ["-ss", str(seconds), *LOCAL, movie, "-an", "-map", "0:v:0",
                           "-vf", filters, "-frames:v", str(b-a), "-threads:v", "1",
                           "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"],
                    600, stdout=data, small=True)
        require(new.stat().st_size == (b-a)*pixels, "Incomplete picture interval")

        def frame(stream, i):
            stream.seek(i*pixels)
            return np.frombuffer(stream.read(pixels), np.uint8).reshape(height, width)

        with uncached(old.open("rb")) as src, uncached(new.open("rb")) as dst:
            def pictures(n, key):
                if motion:
                    return frame(dst, key[0]-a), frame(dst, n-a), frame(dst, key[1]-a)
                return frame(src, key-first), frame(dst, n-a), None

            for n, drawing in keys:
                photo, printed, following = pictures(n, drawing)
                masks = between(photo, printed, following) if motion else questions(photo, printed)
                for kind, mask in masks.items():
                    for size, box in regions(mask, area):
                        rows.append((kind, size, n, drawing, box))
            if sheet:
                for kind in ("light", "ink"):
                    for row in ranked(rows, kind)[:4]:
                        _, _, n, drawing, _ = row
                        photo, printed, following = pictures(n, drawing)
                        views.append(crop_pair(photo, printed, row, following))
    require(read(proof) == record and sha(movie) == record["candidate"] and
            read(within(packet, "packet.json")) == book, "Input changed during scan")
    if views:
        save_review(sheet, np.vstack(views))
    return record["candidate"], len(keys), rows


def report(rows, limit, motion=False):
    for kind in ("light", "ink"):
        group = ranked(rows, kind)
        print(kind, len(group), "regions on", len({r[2] for r in group}),
              "intermediate frames" if motion else "anchors")
        for _, size, n, drawing, box in group[:limit]:
            print(kind, "frame", n, "between" if motion else "drawing", drawing,
                  "box", *box, "samples", size)
    print("Inspect the photograph, the neighbouring poses and the moving print before deciding.")
    return 3 if rows else 0


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("window")
    cli.add_argument("--source", type=Path, required=True)
    cli.add_argument("--packet", type=Path, required=True)
    cli.add_argument("--print", dest="folder", type=Path, required=True)
    cli.add_argument("--frames", type=int, nargs=2, metavar=("START", "STOP"))
    cli.add_argument("--motion", action="store_true", help="Read intermediate positions instead of anchors")
    cli.add_argument("--box", type=int, nargs=4, metavar=("LEFT", "TOP", "RIGHT", "BOTTOM"))
    cli.add_argument("--limit", type=int, default=8, help="Rows per class, 0 lists all")
    cli.add_argument("--sheet", type=Path, help="New private PNG if there are questions")
    cli.add_argument("--wait", type=wait_seconds, default=0)
    args = cli.parse_args()
    require(args.limit >= 0, "Negative output limit")
    with reserve(args.wait):
        plan = select_windows(Plan(DEFAULT, args.source))
        require(args.window in plan.window_rows, "Unknown assignment")
        digest, count, rows = scan(plan, plan.get(args.window), outside(args.folder),
                                   outside(args.packet), args.frames, args.box, args.sheet, args.motion)
    print(args.window, count, "intermediate frames on" if args.motion else "photographed anchors on",
          digest)
    return report(rows, args.limit or None, args.motion)


if __name__ == "__main__":
    os.umask(0o077)
    try:
        sys.exit(main())
    except (KeyError, ValueError, TypeError, OSError, RuntimeError, MemoryError,
            subprocess.SubprocessError) as error:
        raise SystemExit(str(error))
