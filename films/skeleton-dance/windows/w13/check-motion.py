"""W13 checks between the measured poses. Run under the shared CPU guard."""
import argparse
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)
SHAPE = (360, 488, 3)
FRAME_BYTES = int(np.prod(SHAPE))


def frames(path):
    command = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", path, "-map", "0:v:0",
               "-an", "-vf", "scale=488:360:flags=area,format=bgr24",
               "-threads:v", "1", "-fps_mode", "passthrough", "-f", "rawvideo", "-"]
    with subprocess.Popen(command, stdout=subprocess.PIPE) as proc:
        for n in range(7540, 8161):
            block = proc.stdout.read(FRAME_BYTES)
            if len(block) != FRAME_BYTES:
                raise ValueError(f"Truncated at {n}")
            yield n, np.frombuffer(block, np.uint8).reshape(SHAPE)
        if proc.stdout.read(1) or proc.wait(timeout=10):
            raise ValueError("Wrong duration or decode failure")


def runs(line, floor):
    delta = np.diff(np.r_[0, (line > floor).astype(np.int8), 0])
    return list(zip(np.flatnonzero(delta == 1), np.flatnonzero(delta == -1)))


def observations(n, frame):
    light = cv.cvtColor(frame, cv.COLOR_BGR2GRAY)
    facts = {}
    if 7800 <= n < 7806:
        # Count both sides. An extra tooth on one edge cannot make up
        # for an absent one on the other foot.
        for label, x in [("left", 219), ("right", 244)]:
            line = light[18, x:x+21]
            facts[label + "-toes"] = len(runs(line, 139))
    if 7800 <= n < 7818:
        for label, x, right in [("left", 211, 243), ("right", 243, 265)]:
            # Distance of the last shaft to the stone. The cap is at
            # 98–101. Exclude it from the bone search.
            rows = np.where(light[60:97, x:right] > 164)[0]
            facts[label + "-bottom"] = int(rows.max()) + 60 if rows.size else -1
    if 7820 <= n < 7870:
        facts["sky"] = int(light[63:94, 192:266].max())
        facts["cap"] = int(np.sum(light[96:104, 206:262] > 160))
    if 7880 <= n < 8001:
        hand = light[86:98, 220:253]
        facts["hook-areas"] = [int((hand[:, x:y] > 160).sum())
                               for x, y in [(3, 10), (11, 17), (18, 24), (24, 31)]]
        facts["hand-centre"] = [round(float(w.mean()), 3)
                                for w in np.where(hand > 160)]
    if n < 7680 or n >= 8001:
        facts["seat"] = int(light[281:296, 227:251].max())
        facts["breast"] = int(np.ptp(light[218:239, 230:250]))
        facts["moon"] = int(np.ptp(light[98:116, 222:265]))
    return facts

def socket_bridge(frame):
    # Three holes in the frontal view. The slanted right socket nearly
    # touches the nasal opening. All three seeds must remain disjoint.
    light = cv.cvtColor(frame, cv.COLOR_BGR2GRAY)
    _, components = cv.connectedComponents((light[96:116, 173:199] < 86).astype(np.uint8))
    labels = {components[y-96, x-173] for x, y in [(181, 107), (190, 107), (186, 111)]}
    return len(labels) == 3 and 0 not in labels


def assess(rows):
    issues = []
    grip = None
    for n, frame in rows:
        facts = observations(n, frame)
        for side in ("left", "right"):
            if facts.get(side + "-toes", 3) != 3:
                issues.append((n, side + " toe count"))
            if facts.get(side + "-bottom", 96) < 94:
                issues.append((n, side + " side floated above the cap"))
        if "sky" in facts and (facts["sky"] >= 168 or not 64 <= facts["cap"] <= 184):
            issues.append((n, "visible intrusion or lost lip during the pause"))
        if n == 7723:
            cheek = cv.cvtColor(frame[148:161, 217:230], cv.COLOR_BGR2GRAY)
            upper = np.any(cheek[1:6, :5] < 140)
            lower = np.any(cheek[7:12, 6:] < 140)
            if not (upper and lower and 10 <= (cheek < 140).sum() <= 33):
                issues.append((n, "lost the curved cheek stroke"))
        if 7880 <= n < 7951 and not socket_bridge(frame):
            issues.append((n, "frontal sockets and nose meet"))
        if "hook-areas" in facts:
            if min(facts["hook-areas"]) < 7:
                issues.append((n, "missing knuckle"))
            centre = np.array(facts["hand-centre"])
            if grip is None:
                grip = centre
            if not np.isfinite(centre).all() or np.linalg.norm(centre - grip) > 1.4:
                issues.append((n, "sliding hand"))
        if "moon" in facts:
            if facts["seat"] >= 75:
                issues.append((n, "lost seat"))
            if facts["moon"] > 17 or facts["breast"] > 18:
                issues.append((n, "broken smooth field"))
    return issues


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    source = cli.add_mutually_exclusive_group(required=True)
    source.add_argument("--picture", type=Path, help="621-slot silent print")
    source.add_argument("--descent", type=Path, help="Local study of the 18 slots above the cap")
    args = cli.parse_args()
    if args.descent:
        rows = ((n, cv.imread(str(args.descent / f"{n}.png"))) for n in range(7800, 7818))
    else:
        rows = frames(args.picture)
    issues = assess(rows)
    if issues:
        for n, reason in issues[:18]:
            print(n, reason)
        raise SystemExit(f"{len(issues)} local failures")
    if args.descent:
        print("Both shins and feet checked through descent.")
    else:
        print("621 frames inspected. Seat, moon, breast, toe groups, occlusion, pause, nose and grip checked.")


if __name__ == "__main__":
    main()

