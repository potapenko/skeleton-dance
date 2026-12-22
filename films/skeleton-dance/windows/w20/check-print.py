"""Check the actual print against the C++ study on every 60 Hz slot."""

import argparse
import csv
from pathlib import Path
import subprocess
import tempfile

from compare import COUNT, W, H, decode, one, cv, np
from survey import FIRST, END, clock


def slot_table(packet):
    with (packet / "timeline.csv").open() as f:
        rows = [r for r in csv.DictReader(f) if FIRST <= int(r["source_drawing"]) <= END]
    slots = [int(r["film_start"])-12197 for r in rows]
    if len(slots) != 261 or slots[0] != 0 or slots[-1] != COUNT or np.min(np.diff(slots)) < 2:
        raise ValueError("Unexpected exposure sequence")
    return slots


def inspect(packet, study, movie):
    slots = slot_table(packet)
    peaks = []
    misses = []
    losses = []
    changes = []
    previous = None
    count = 0
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "decoded.bgr"
        decode(movie, path)
        cmd = [study, "3", "3", "0"]
        with path.open("rb") as samples, subprocess.Popen(
                cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as process:
            process.stdin.write((" ".join(map(str, slots+list(range(12197, 12848))))+"\n").encode())
            process.stdin.close()
            for n in range(COUNT):
                print_bgr = one(samples)
                y = cv.cvtColor(print_bgr, cv.COLOR_BGR2GRAY)
                unlit = np.frombuffer(process.stdout.read(W*H*36), np.uint8)
                field = cv.resize(unlit.reshape(H*3, W*3, 4), (W, H), interpolation=cv.INTER_AREA)
                # Mid-grey is the empty set in the diagnostic. The two
                # interior tests leave an antialiased fringe on both sides.
                enamel = field[:, :, 1] > 193
                ink = field[:, :, 1] < 22
                lost = enamel & (y < 165)
                filled = ink & (y > 92)
                if not enamel.any() or not ink.any():
                    raise ValueError("An isolated layer is absent")
                count += int(enamel.sum())
                damage = (lost | filled).astype(np.uint8)
                block = cv.boxFilter(damage, cv.CV_16U, (5, 5), normalize=False)
                _, worst, _, pos = cv.minMaxLoc(block)
                peaks.append((int(worst), n+12197, pos))
                losses.append((int(lost.sum()), int(filled.sum())))
                if previous is not None:
                    changes.append((float(np.abs(y.astype(np.int16)-previous).mean()), n+12197))
                previous = y
                d = FIRST + int(np.searchsorted(slots, n, side="right")) - 1
                if n == slots[d-FIRST] and clock(d)[0] == 4880:
                    # Follow the light across the actual thin wrist, even
                    # on returns with a slight difference of registration.
                    patch = y[294:314, 151:206]
                    _, labels = cv.connectedComponents(np.uint8(patch > 133))
                    left = set(labels[:, :15].ravel()) - {0}
                    right = set(labels[:, 42:].ravel()) - {0}
                    misses.append((n+12197, int(np.count_nonzero(patch[:, 15:42] > 133)),
                                   bool(left & right)))
            if process.wait(timeout=20) != 0:
                raise ValueError("Short C++ comparison")
    print("Interior samples", count, "worst local loss", max(peaks),
          "missed light, filled ink", np.sum(losses, axis=0).tolist())
    print("Mean absolute luma step, quietest and largest", min(changes), max(changes))
    print("Wrist returns, frame / bright area / unsplit light", misses)
    # The metacarpals have genuine ink seams. A connected bright island
    # is informative but not required across the outline of a joint.
    if len(misses) != 14 or any(v < 35 for _, v, _ in misses):
        raise ValueError("Missing support on a returning bounce")
    if max(peaks)[0] >= 4 or min(changes)[0] < .10:
        raise ValueError("Local loss of ink or enamel, or a frozen slot")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("packet", "study", "movie"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    inspect(args.packet, args.study, args.movie)
