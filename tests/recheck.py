"""Replay the signed camera controls on a colour or depth print. Never change a verdict."""
import argparse
from collections import defaultdict, deque
from pathlib import Path
import os
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "engine"), str(ROOT)]
from editorial import check_movie, decode, expand_checks, verify
from history import latest
from media import sha, uncached
from measure import cv, measure, mono, np
from reference import decode_reference
from serial import reserve, wait_seconds
from units import DEFAULT, Plan, outside, read, require, within
from windows import neighbours, select_windows


def rim(image):
    """The first bright stroke measured inward from each side of the screen."""
    fields = []
    for side in (image, image[::-1], image.T, image.T[::-1]):
        strip = side[:27]
        bright = strip > 144
        x = np.arange(strip.shape[1])
        y = bright.argmax(axis=0)
        # A line cut by the original camera can reappear as a flat end
        # when the already trimmed shape moves back inside the aperture.
        change = strip[y, x].astype(int) - strip[np.maximum(y - 2, 0), x]
        flat = (y >= 2) & (change >= 55)
        marks = np.zeros(strip.shape, np.uint8)
        marks[y[flat], x[flat]] = 1
        run = cv.boxFilter(marks, cv.CV_16U, (19, 3), normalize=False,
                           borderType=cv.BORDER_CONSTANT)
        fields.append((bright[:2].any(axis=0), y, run[y, x] * flat))
    return fields


def detached(previous, current, following):
    """Nominate moving straight ends. An editor must identify the moving part."""
    for name, old, now, new in zip(("top", "bottom", "left", "right"),
                                    previous, current, following):
        old_contact, contact, new_contact = old[0], now[0], new[0]
        at_risk = (old_contact | new_contact) & ~contact
        depth, width = now[1:]
        score = width * at_risk
        x = int(score.argmax())
        if score[x] >= 16:
            yield name, x, int(depth[x])


def replay(plan, unit, proof, negative, print_frame):
    """Use the photographed clock, recurrence positions and original levels."""
    timetable = defaultdict(list)
    for rule, local in expand_checks(unit.review(), proof["recurrences"]):
        timetable[local].append(rule)
    issues, edges = defaultdict(list), defaultdict(list)
    checks = 0
    history = deque(maxlen=3)
    cuts = {slot for i, slot in enumerate(plan.shot_slots) if plan.boundary(i) == "cut"}
    for local in range(unit.length):
        absolute = unit.start + local
        frame = print_frame(local)
        if absolute in cuts:
            history.clear()
        history.append(rim(mono(frame)))
        # Only compare neighbouring phases of the same action. A real
        # exposure on the middle slot is already a registered pose.
        if len(history) == 3:
            middle = absolute - 1
            key = plan.drawing(middle)
            if plan.anchors[key] < middle:
                for edge, x, gap in detached(*history):
                    edges[edge].append((middle, x, gap))
        for rule in timetable[local]:
            if "reference_frames" in rule:
                views = [mono(negative(unit.start + j)) for j in rule["reference_frames"]]
                original = np.median(np.stack(views), axis=0).astype(np.uint8)
            else:
                original = negative(absolute)
            metrics, ok = measure(original, frame, rule)
            if not ok:
                issues[rule["name"]].append((absolute, metrics))
            checks += 1
    require(checks == len(proof["measurements"]), "Incomplete replay of the signed controls")
    return checks, issues, edges


def inspect(plan, unit, series, folder):
    review = latest(outside(series))
    actor, _ = verify(plan, unit, review)
    proof = read(within(review, "proof.json"))
    packet = outside(Path(proof["packet"]["folder"]))
    source = within(packet, "original.mkv")
    movie = within(folder, "picture.mp4")
    record = within(folder, "render.json")
    printed = read(record)
    require(printed["assignment"] == unit.contract() and printed["rehearsal"] is False
            and printed["before"] == sha(actor) and printed["candidate"] == sha(movie),
            "Wrong source pass, time range or picture")
    check_movie(movie, plan, unit, True)
    first, stop = neighbours(plan, unit)
    width, height = plan.data["source_grid"]
    plane = width * height
    with TemporaryDirectory(prefix="frame-controls-") as temp:
        sheet = Path(temp) / "source.y"
        picture = Path(temp) / "print.bgr"
        decode_reference(source, sheet)
        require(sheet.stat().st_size == plane * (stop - first)
                and sha(sheet) == read(packet / "packet.json")["planes"],
                "The decoded packet changed")
        decode(movie, picture, width, height, unit.length)
        with uncached(sheet.open("rb")) as drawings, uncached(picture.open("rb")) as frames:
            def reference(slot):
                drawings.seek(plane * (plan.drawing(slot) - first))
                return np.frombuffer(drawings.read(plane), "u1").reshape(height, width)

            def projected(local):
                frames.seek(local * plane * 3)
                return np.frombuffer(frames.read(plane * 3), "u1").reshape(height, width, 3)

            result = replay(plan, unit, proof, reference, projected)
    require(printed == read(record) and sha(movie) == printed["candidate"]
            and read(review / "proof.json") == proof and latest(series) == review,
            "Review or movie changed during replay")
    return result


def outcome(issues, edges):
    """An edge nomination is pending review even when every scheduled rule passed."""
    if issues:
        return 1
    return 3 if edges else 0


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("window")
    cli.add_argument("--source", type=Path, required=True)
    cli.add_argument("--series", type=Path, required=True)
    cli.add_argument("--print", dest="folder", type=Path, required=True)
    cli.add_argument("--wait", type=wait_seconds, default=0)
    args = cli.parse_args()
    with reserve(args.wait):
        plan = select_windows(Plan(DEFAULT, args.source))
        require(args.window in plan.window_rows, "Unknown window")
        checks, issues, edges = inspect(plan, plan.get(args.window), outside(args.series),
                                        outside(args.folder))
    print(args.window, checks, "registered measurements")
    for name, entries in issues.items():
        print("Recheck", name, "at", [n for n, _ in entries], "first result", entries[0][1])
    for direction, entries in edges.items():
        print("Inspect edge", direction, "(frame, position, gap)", entries)
    print("Review neighbouring poses at both sizes and record each disposition separately.")
    return outcome(issues, edges)


if __name__ == "__main__":
    os.umask(0o077)
    try:
        sys.exit(main())
    except (OSError, RuntimeError, ValueError, MemoryError) as exc:
        raise SystemExit(str(exc)) from exc
