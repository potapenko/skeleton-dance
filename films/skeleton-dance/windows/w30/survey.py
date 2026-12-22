"""Read w30 camera samples locally. Record landmarks before fitting any curves."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
MASTER = "3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
PLANES = "2cb2bcdc393ddbfa31fa10f3f2b43af6dfb857372eda1cb157b326cd2d6d558c"
CPU = ["ffmpeg", "-nostdin", "-loglevel", "error", "-xerror", "-threads", "1",
       "-filter_threads", "1", "-filter_complex_threads", "1"]
DIVE = [7588, *range(7589, 7613, 2)]
TURN = [*range(7627, 7653), *range(7658, 7665), *range(7682, 7693)]
DUST = list(range(7613, 7620))


def original(packet):
    with (packet.parent / "source.webm").open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != MASTER:
            raise ValueError("Select the supplied edition")
    rows = list(csv.DictReader((packet / "timeline.csv").open()))
    if ([int(r["source_drawing"]) for r in rows] != list(range(7576, 7936))
            or [int(r["source_drawing"]) for r in rows if r["ownership"] == "owned"]
            != list(range(7588, 7936)) or int(rows[12]["film_start"]) != 18989
            or int(rows[-1]["film_stop"]) != 19861):
        raise ValueError("Wrong camera interval")
    digest = hashlib.sha256()
    with sp.Popen(CPU + ["-i", packet / "original.mkv", "-pix_fmt", "gray",
                         "-fps_mode", "passthrough", "-threads", "1",
                         "-f", "rawvideo", "-"], stdout=sp.PIPE) as process:
        for row in rows:
            block = process.stdout.read(488 * 360)
            digest.update(block)
            yield int(row["source_drawing"]), np.frombuffer(block, np.uint8).reshape(360, 488)
        if process.stdout.read(1) or process.wait(timeout=20) or digest.hexdigest() != PLANES:
            raise ValueError("Unverified drawing sequence")


def step(d):
    """The kick repeats on fours, the running cycle on eights."""
    if 7653 <= d <= 7657:
        return 7643 + (d - 7643) % 8
    if 7665 <= d <= 7681:
        return 7661 + (d - 7661) % 4
    if 7693 <= d <= 7754:
        return 7685 + (d - 7685) % 8
    return d


# Search fences in camera units. They exclude the distant sunlit rail,
# white chips of tree bark and the moving edges of the stone.
# The six upper extremities are sometimes clipped by the camera itself.
# Each triple gives height and the two outer limits of the search.
SHAFT = {
    7588: [(0,146,375),(34,119,344),(38,118,249),(94,78,222),(104,78,155),
           (120,71,144),(142,60,154),(165,58,144),(200,53,131),(230,54,124),
           (235,48,108),(275,48,108),(282,49,103),(300,52,103),(307,54,102),(327,54,101)],
    7589: [(0,145,286),(47,112,260),(110,77,220),(120,74,148),(142,74,142),
           (154,74,148),(224,63,148),(260,66,137),(265,66,117),(282,66,113),
           (304,67,111),(310,67,111),(327,67,111)],
    7591: [(0,143,250),(74,97,236),(134,72,221),(144,73,183),(152,70,137),
           (190,83,144),(260,77,161),(308,79,158),(311,80,129),(327,78,125)],
    7593: [(0,129,216),(55,119,216),(143,92,213),(170,95,223),(184,82,175),
           (206,84,155),(235,90,172),(278,95,170),(322,95,168),(328,94,165)],
    7595: [(0,151,219),(93,116,233),(139,107,227),(201,95,223),(218,88,174),
           (239,98,169),(261,116,185),(327,110,184)],
    7597: [(35,156,213),(94,142,223),(167,111,217),(225,94,231),(244,91,175),
           (271,117,179),(328,119,184)],
    7599: [(55,145,205),(132,130,216),(189,117,210),(229,101,220),(239,105,222),
           (249,110,206),(253,104,175),(276,91,177),(284,115,156),(296,118,181),
           (308,118,190),(334,117,190)],
    7601: [(93,141,193),(187,109,210),(213,103,210),(226,91,167),(251,85,180),
           (283,63,189),(292,57,190),(305,91,200),(336,104,200)],
    7603: [(129,128,186),(182,129,178),(194,115,180),(221,95,207),(244,88,201),
           (274,76,198),(283,56,177),(300,49,177),(335,52,182)],
    7605: [(177,116,183),(220,109,191),(247,84,202),(274,69,199),(289,64,179),
           (301,41,187),(317,31,190),(332,28,189)],
    7607: [(217,123,181),(244,104,192),(258,91,198),(280,66,199),(291,72,196),
           (303,52,194),(310,47,192),(327,42,195)],
    7609: [(261,125,193),(282,120,187),(298,85,190),(311,65,191),(328,41,190)],
    7611: [(302,121,183),(312,118,186),(328,84,184)],
}
# Span of each new silhouette below the edge of the cap.
WRIST = {
    7703: (205,322,254,328), 7705: (215,305,272,328),
    7707: (218,294,297,328), 7709: (216,267,310,328),
    7711: (216,258,320,328), 7713: (215,250,326,328),
    7715: (215,244,338,328), 7717: (214,234,368,328),
}
# Protect the forearm as it clears the slab on the way back.
LIFT = {
    7755:(211,232,453,348), 7756:(209,231,452,349),
    7757:(211,230,448,351), 7761:(212,229,436,350),
    7762:(213,234,423,343), 7763:(211,245,405,327),
    7764:(211,258,392,327), 7765:(206,269,352,327),
    7766:(190,265,312,327), 7767:(204,286,282,327),
    7768:(210,302,256,327)
}


def runs(bits):
    return np.flatnonzero(np.diff(np.r_[0, bits, 0])).reshape(-1, 2)


def count(img, x, y, axis, level):
    """Count individual alternating marks, including partial one-pixel runs."""
    rows = img.T if axis == "x" else img
    origin, offset = (x, y) if axis == "x" else (y, x)
    result = []
    for n, line in enumerate(rows):
        marks = runs(line > level)
        if len(marks):
            result.append([origin + n, len(marks), *(marks + offset).ravel().tolist()])
    return result


def inventory(d, a):
    crops = {}
    if d in DIVE:
        for i, (bottom, l, r) in enumerate(SHAFT[d][1:]):
            top = SHAFT[d][i][0]
            crops[f"fold-{i}"] = (l, top, r, bottom + 1, 153)
    if d in [7588,7589,7591]:
        crops["jaw-and-socket"] = (54, {7588:218,7589:253,7591:292}[d],125,328,135)
    if 7613 <= d <= 7619:
        crops["impact"] = (0,321,488,360,159)
        crops["puffs"] = (284,210,488,354,152)
    if 7627 <= d <= 7754:
        crops["two-feet"] = (276 if d<7685 else 348,214,488,356,169)
    if 7703 <= d <= 7754:
        crops["wrist"] = (*WRIST[min(7717, d if d%2 else d-1)],158)
    if 7755 <= d <= 7768:
        crops["grasp"] = (*LIFT[7757 if 7757 <= d <= 7760 else d],156)
    if d == 7807 or d >= 7925:
        for k, (l,t,r,b) in enumerate([(65,45,426,142),(173,166,322,232),(119,286,372,316)]):
            crops[f"card-{k}"] = (l,t,r,b,max(1, int(a[t:b,l:r].max()*.48)))
    for name,(x,y,r,b,level) in crops.items():
        patch = a[y:b,x:r]
        yield dict(drawing=d, pose=step(d), part=name, level=level, xyxy=[x,y,r,b],
                   across=count(patch,x,y,"y",level), down=count(patch,x,y,"x",level))


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packet",type=Path)
    parser.add_argument("report",type=Path)
    args=parser.parse_args()
    with args.report.open("x") as output:
        for index, drawing in original(args.packet):
            for feature in inventory(index, drawing):
                print(json.dumps(feature,separators=(",",":")), file=output)
