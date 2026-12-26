"""Compare the eight stages of the gallop with their returns in the two w29 prints."""
import argparse
import csv
from pathlib import Path
import subprocess as sp
import sys

import cv2 as cv
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, packets, sha, streams
from units import outside, read, require, within

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
SCALE = 6
TOP, BOTTOM = 232, 348
FIRST, CROUCH, STOP = 18761, 18934, 18956
SAMPLE = 18801
EARLIER = "2814d4adc94b846ba050c2a6e52ef99e08201abc564334467f2109e19353b1b8"
PROGRAM = "9bb96b9ce8152e90a0ad39e5054ea1e0742441fbe0417489022b966d642b17d1"
COLOUR = "0a247b4848d728d3a01bbded437a7765a90dcc11a4e4b05c10d3468516e2de86"
NEGATIVE = "9eef5deb17fbc8ee3ae5df6a88131c6491ef1b1194ebea686fbf25bda568d384"
TIMELINE = "80cc4f17ce692b4ef11088cae88ec801207a7a9ea9a94b5d2689501b5414e9f4"


def registered(root):
    folder = within(root, "w29")
    record = read(within(folder, "render.json"))
    clip = within(folder, "picture.mp4")
    unit = record["assignment"]
    require(unit["id"] == "w29" and unit["slots"] == [18111, 18989]
            and unit["exposures"] == [7237, 7588] and not record["rehearsal"]
            and record["block"] == 24
            and record["intervals"] == [[i, min(i+24, 18989)] for i in range(18111, 18989, 24)]
            and record["candidate"] == sha(clip), "Expected a registered w29 print")
    return clip, record


def registration(anchor, other):
    # The background rolls past the feet. Read the displacement of the
    # repeated body, using the same fixed gate as the measurement book.
    screen = other[179:347, 59:442]
    template = anchor[185:341, 65:436]
    scores = cv.matchTemplate(screen, template, cv.TM_CCOEFF_NORMED)
    _, quality, _, (x, y) = cv.minMaxLoc(scores)
    require(quality > .44, "Unrecognised return in the supplied drawings")

    def peak(values, k):
        require(0 < k < len(values)-1, "Return outside the camera tolerance")
        a, b, c = map(float, values[k-1:k+2])
        return k - 6 + (a-c) / (2*(a+c-2*b)) if a+c != 2*b else k-6

    return np.array([peak(scores[y], x), peak(scores[:, x], y)])


def photograph(packet):
    film, table = within(packet, "original.mkv"), within(packet, "timeline.csv")
    require(sha(film) == NEGATIVE and sha(table) == TIMELINE, "Different w29 reference")
    with table.open() as stream:
        rows = {int(r["source_drawing"]): r for r in csv.DictReader(stream)}
    start = {n: int(rows[n]["film_start"]) for n in range(7497, 7576)}
    require((start[7497], start[7513], start[7566], start[7575]) == (FIRST, SAMPLE, CROUCH, STOP),
            "Check the beginning and end of the run")
    # All source pictures are independently seekable in the FFV1 packet.
    args = CPU + ["-ss", f'{int(rows[7497]["clip_ms"])/1000:.3f}'] + LOCAL + [
        film, "-map", "0:v:0", "-an", "-vf", "format=gray", "-frames:v", "78",
        "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    raw = np.frombuffer(sp.check_output(args, timeout=30), "u1").reshape(78, 360, 488)
    original = dict(enumerate(raw, 7497))
    # Each item gives a source drawing, a column and three ordered rows.
    # Read them on their native grid before checking the screen positions.
    for n, x, top, ink, low in [(7515,158,322,324,326), (7515,408,324,326,328),
                                (7516,271,313,315,317), (7517,109,322,324,325),
                                (7517,286,325,326,328), (7518,143,311,313,317)]:
        high, trough, other = original[n][[top, ink, low], x].astype(int)
        require(min(high, other) >= trough+35, f"Read the two tips at {n}, x={x}")
        print("source", n, x, "light, ink, light", high, trough, other)
    # A damaged patch on 7517 interrupts the second tip. Its shorter
    # stroke is readable on 7501. Do not continue it past the first.
    a = original[7501][290]
    require(min(a[429], a[433]) > a[431]+35, "Check the dimmer trailing return")
    for key in (7573, 7574):
        row = original[key][241].astype(int)
        require(min(row[425], row[441]) > row[433]+32, "Check the two extended shins")
    offsets = {n: registration(original[7497+(n-7497) % 8], im)
               for n, im in original.items() if n < 7566}
    samples = {}
    for n in range(7497, 7566):
        for f in range(start[n], start[n+1]):
            t = (f-start[n])/(start[n+1]-start[n])
            samples[f] = offsets[n]*(1-t) + offsets.get(n+1, np.zeros(2))*t
    return samples


# Positions are on the camera at 18801–18820. The marks follow the
# photographed registration on each return. A span must connect two
# opposite sections without a break or a merger. Negative counts mean
# that the toes run down the image instead of across it.
# (left, top, exclusive right, exclusive bottom, signed number of strokes)
SPANS = (
    ((385, 326, 403, 339, 2), (148, 301, 163, 318, 2)),
    ((386, 330, 401, 345, 2), (149, 304, 163, 321, 2)),
    ((316, 298, 326, 318, 2),),
    ((81, 248, 91, 262, 3), (312, 305, 329, 324, 2)),
    ((316, 311, 326, 330, 2),),
    ((152, 318, 165, 331, 2), (403, 317, 412, 333, 2)),
    ((152, 322, 165, 337, 2), (404, 323, 411, 339, 2)),
    ((265, 301, 272, 317, 2), (253, 279, 267, 295, 2)),
    ((267, 306, 275, 323, 2), (254, 287, 272, 301, 2)),
    ((269, 309, 277, 325, 2), (258, 290, 270, 305, 2)),
    ((108, 319, 136, 330, 2), (284, 323, 294, 333, 2),
     (425, 278, 438, 299, -2)),
    ((112, 317, 135, 327, 2), (288, 317, 297, 328, 2),
     (427, 279, 440, 299, -2)),
    ((306, 305, 314, 333, 4),),
    ((306, 306, 314, 335, 4), (141, 305, 147, 327, 4)),
    ((307, 301, 314, 330, 4),),
    ((364, 300, 383, 315, -2), (320, 316, 329, 332, 2)),
    ((359, 298, 381, 309, -2),),
    ((375, 305, 386, 325, 2),),
    ((372, 302, 387, 322, 2), (174, 304, 201, 312, -3)),
    ((362, 293, 374, 318, 2),),
)

# This is not a ninth repeat. The final lean already raises the
# leading foot at 18932. The gathering step comes into view on 18933
# and the shins straighten through the last four-frame hold.
PUSH = {
    18932: ((108, 312, 134, 323, 2), (284, 319, 294, 329, 2), (425, 277, 437, 296, -2)),
    18933: ((135, 317, 144, 335, 2), (355, 322, 368, 338, 2)),
    18934: ((135, 310, 144, 330, 2), (355, 319, 368, 335, 2)),
    18935: ((135, 303, 144, 322, 2), (355, 316, 368, 332, 2)),
    18936: ((138, 280, 147, 301, 2), (316, 311, 326, 331, 2)),
    18937: ((138, 271, 147, 295, 2), (316, 309, 326, 329, 2)),
    18938: ((370, 306, 379, 325, 2),),
    18939: ((370, 306, 379, 324, 2),),
    18940: ((374, 309, 382, 328, 2),),
    18941: ((383, 319, 401, 336, 2),),
    18942: ((388, 322, 404, 340, 2),),
    18943: ((313, 304, 324, 323, 2),),
    18944: ((313, 304, 324, 323, 2), (397, 325, 414, 337, 2)),
    18945: ((316, 303, 325, 321, 2), (404, 324, 417, 336, 2)),
    18946: ((255, 270, 278, 287, 2), (417, 328, 428, 336, 2)),
    18947: ((255, 267, 278, 286, 2), (422, 327, 431, 336, 2)),
    18948: ((404, 321, 418, 334, 2),),
    18949: ((404, 321, 425, 334, 2),),
    18950: ((412, 320, 429, 334, 2),),
    18955: ((433, 294, 446, 308, 2),),
}
for held in range(18951, 18955):
    PUSH[held] = ((432, 322, 447, 335, 2), (402, 233, 462, 254, -2))



def cut(image, box, delta):
    x, y = np.rint(delta*SCALE).astype(int)
    l, t, r, b = box
    return image[(t-TOP)*SCALE+y:(b-TOP)*SCALE+y, l*SCALE+x:r*SCALE+x]


def spanning(image, count):
    if count > 0:
        image = image.T
    _, _, data, _ = cv.connectedComponentsWithStats(np.uint8(image > 145), connectivity=8)
    return int(np.count_nonzero(data[1:, cv.CC_STAT_HEIGHT] == len(image)))


def inspect(image, slot, offsets):
    if slot in PUSH:
        spans, delta = PUSH[slot], np.zeros(2)
    else:
        phase = (slot-FIRST) % 20
        spans = SPANS[phase]
        delta = offsets[slot] - offsets[SAMPLE+phase]
    failed = []
    for *box, count in spans:
        length = spanning(cut(image, box, delta), count)
        if length != abs(count):
            failed.append((slot, tuple(box), abs(count), length))
    return failed


# These columns are in fixed screen coordinates on the named frame.
# Read the middle of a camera pixel. Keep both ivory strips and an
# ink minimum between them. A split elsewhere cannot satisfy this.
VALLEYS = {
    18806: ((158, 322, 324, 326), (408, 324, 326, 328)),
    18811: ((109, 322, 324, 325), (286, 325, 327, 329)),
}

# A previous failure is identified by the frame and the left edge
# of its region in SPANS or PUSH. Include every stage of the stride.
WITNESSES = {
    18801: (385, 148), 18804: (81, 312), 18806: (152, 403),
    18808: (265,), 18809: (267,), 18811: (108, 284, 425),
    18812: (112, 288, 427), 18814: (141, 306), 18816: (320,),
    18819: (372, 174), 18932: (108, 284, 425), 18934: (135, 355),
    18936: (138, 316), 18939: (370,), 18941: (383,), 18944: (397,),
    18946: (255, 417), 18949: (404,), 18951: (432,), 18955: (433,),
}


def samples(image, x, ys):
    u = x*SCALE + 1
    return [round(float(image[(y-TOP)*SCALE+1:(y-TOP+1)*SCALE-1,
                              u:u+SCALE-2].mean())) for y in ys]


def check_marks(image, slot, earlier):
    for x, high, ink, low in VALLEYS.get(slot, ()):
        a, b, c = samples(image, x, [high, ink, low])
        print("earlier" if earlier else "current", slot, x, "light, ink, light", a, b, c)
        if earlier:
            require(b > 145, f"Expected the filled gap at {slot}, x={x}")
        else:
            require(min(a, c) > 155 and b < 75, f"Lost the gap at {slot}, x={x}")
    if slot == 18811:
        # The earlier plate carries three specks into open space.
        for x, y in ((114, 317), (286, 321), (367, 268)):
            level, = samples(image, x, [y])
            require(level > 160 if earlier else level < 145,
                    f"Check the patch between bones at {slot}, ({x}, {y})")
    if slot in range(18951, 18955):
        # At the hold a false third shaft used to move with the pair.
        a, b, c = (samples(image, x, [241])[0] for x in (424, 433, 442))
        require(min(a, c) > 155 and (b > 155 if earlier else b < 145),
                f"Check the open space between the rear legs at {slot}")


def untouched(earlier, current, intervals):
    # Only full production prints have matching 24-frame coding blocks.
    # Skip a block when any of its pictures contains an edited pose.
    before, after = [sorted(packets(f, "v:0"), key=lambda p: int(p["pts"]))
                     for f in (earlier, current)]
    require(len(before) == len(after) == 878, "Incomplete w29 print")
    protected = [i-18111 for a, b in intervals if b <= FIRST or a >= STOP
                 for i in range(a, b)]
    for i in protected:
        require(before[i]["data_hash"] == after[i]["data_hash"],
                f"Unrelated change in a protected block at {18111+i}")
    print(len(protected), "protected packets unchanged")


def evaluate(path, origin, count, offsets, start, stop, *, earlier=False):
    info = streams(path)
    require(len(info) == 1, "Use a silent print")
    video = info[0]
    require(video["codec_name"] == "h264" and video["width"] == 2928
            and video["height"] == 2160 and video["r_frame_rate"] == "60/1"
            and video["pix_fmt"] == "yuv420p" and video["color_range"] == "tv"
            and all(video[key] == "bt709" for key in
                    ("color_space", "color_transfer", "color_primaries"))
            and int(video["nb_frames"]) == count, "Wrong print format or cadence")
    require(origin <= start < stop <= origin+count, "Incomplete interval")
    # Seek just before the exact timestamp. FFmpeg accepts microseconds.
    seek = max(0., (start-origin)/60 - .000002)
    args = CPU + ["-ss", f"{seek:.6f}"] + LOCAL + [
        path, "-map", "0:v:0", "-an",
        "-vf", f"extractplanes=y,crop=2928:{(BOTTOM-TOP)*SCALE}:0:{TOP*SCALE}",
        "-frames:v", str(stop-start), "-fps_mode", "passthrough",
        "-threads:v", "1", "-pix_fmt", "gray", "-f", "rawvideo", "pipe:1"]
    shape = ((BOTTOM-TOP)*SCALE, 488*SCALE)
    size = shape[0]*shape[1]
    failures = []
    still = None
    with sp.Popen(args, stdout=sp.PIPE) as proc:
        for slot in range(start, stop):
            raw = proc.stdout.read(size)
            require(len(raw) == size, f"Missing picture at {slot}")
            image = np.frombuffer(raw, np.uint8).reshape(shape)
            failures.extend(inspect(image, slot, offsets))
            check_marks(image, slot, earlier)
            if not earlier and 18951 <= slot <= 18955:
                # Compare ivory, not the moving field between the two legs.
                support = image[:(342-TOP)*SCALE, 402*SCALE:] > 145
                if slot == 18951:
                    still = support
                else:
                    ratio = float(np.mean(support != still))
                    require(ratio < .001 if slot < 18955 else ratio > .1,
                            f"Check the last hold and release at {slot}")
        require(not proc.stdout.read(1) and proc.wait(timeout=15) == 0, "Incomplete decode")
    print(start, stop, "failed spans", len(failures))
    return failures


# Each key gives one photographed pose or its departing half-step.
# The numbers are in the 488 by 360 camera. Test the shared length
# of the crests, then the two longer ones where the third has ended.
FLIGHT_SPANS = {
    18956: ((400, 176, 447, 199, 2), (458, 274, 474, 295, 3)),
    18960: ((451, 248, 470, 269, 3), (475, 244, 488, 255, 2)),
    18961: ((438, 216, 460, 237, 2), (463, 218, 487, 232, 3)),
    18965: ((431, 191, 452, 211, 2), (455, 193, 478, 207, 3)),
    18966: ((424, 164, 446, 187, 3), (450, 171, 472, 191, 3)),
    18970: ((414, 146, 437, 164, 3), (439, 150, 465, 168, 3)),
    18971: ((412, 115, 435, 132, 2), (436, 127, 458, 141, 3)),
    18975: ((402, 95, 427, 112, 2), (428, 107, 449, 120, 3)),
    18976: ((381, 72, 410, 90, 3), (410, 80, 438, 97, 3)),
    18980: ((368, 54, 397, 70, 3), (380, 72, 397, 74, 2), (398, 62, 424, 77, 3)),
    18981: ((349, 36, 378, 43, 3), (378, 39, 413, 53, 2)),
    18985: ((320, 24, 353, 29, 3), (354, 26, 388, 36, 2)),
}

SOURCE_ROWS = (
    (7575, 185, (412, 431), (420,)),
    (7575, 282, (461, 466, 470), (464, 468)),
    (7577, 222, (445, 450), (448,)),
    (7577, 224, (468, 473, 479), (470, 476)),
    (7579, 178, (432, 437, 441), (434, 439)),
    (7579, 178, (455, 459, 465), (457, 462)),
    (7581, 126, (424, 429), (426,)),
    (7581, 130, (441, 445, 450), (443, 448)),
    (7583, 81, (393, 399, 405), (396, 403)),
    (7583, 81, (414, 420, 425), (417, 423)),
    (7585, 38, (357, 363, 371), (360, 367)),
    (7585, 41, (383, 397), (389,)),
)


def release_photos(packet):
    # The packet includes twelve earlier drawings. Read the actual
    # exposure index, not a local frame number of the final movie.
    with within(packet, "timeline.csv").open() as source:
        rows = {int(q["source_drawing"]): q for q in csv.DictReader(source)}
    start = int(rows[7575]["clip_drawing"])
    require(all(int(rows[n]["film_start"]) == STOP + 5*j
                and int(rows[n+1]["film_start"]) == STOP + 5*j+3
                for j, n in enumerate(range(7575, 7587, 2)))
            and int(rows[7587]["film_start"]) == 18986, "Different release cadence")
    command = CPU + LOCAL + [within(packet, "original.mkv"), "-map", "0:v:0", "-an",
        "-vf", f"trim=start_frame={start}:end_frame={start+12},format=gray",
        "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    raw = sp.check_output(command, timeout=40)
    pictures = dict(enumerate(np.frombuffer(raw, "u1").reshape(12, 360, 488), 7575))
    # Read each return on the other side of the moving tree or fence.
    # The weak second line over the hook has less light than its mate.
    for n, y, crests, troughs in SOURCE_ROWS:
        for code in (n, n+1):
            row = pictures[code][y].astype(int)
            for x, a, b in zip(troughs, crests, crests[1:]):
                require(min(row[a], row[b]) >= row[x]+35,
                        f"Check the negative at {code}, column {x}, row {y}")
    for n in (7577, 7578):
        require(int(pictures[n][242:247, 456:460].min()) < 45,
                f"Missing the short ink hook on {n}")


def flight_views(path):
    # Both comparison inputs have already passed the stream and clock
    # checks. Decode the two complete blocks in presentation order.
    command = CPU + ["-ss", "14"] + LOCAL + [path, "-an", "-map", "0:v:0",
        "-vf", "extractplanes=y", "-frames:v", "38", "-fps_mode", "passthrough",
        "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    with sp.Popen(command, stdout=sp.PIPE) as proc:
        try:
            for frame in range(18951, 18989):
                data = proc.stdout.read(2928*2160)
                require(len(data) == 2928*2160, f"Missing flight frame {frame}")
                yield frame, np.frombuffer(data, "u1").reshape(2160, 2928)
            require(not proc.stdout.read(1) and proc.wait(timeout=15) == 0,
                    "Incomplete flight decode")
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=5)


def check_flight(first, last):
    # Follow both the cast and the objects moving behind it. At 18971
    # a piece of the fence used to ride above the moving rail.
    ground = {18956: ((420, 185), (425, 191), (476, 276)),
              18960: ((472, 248),), 18961: ((398, 134),),
              18966: ((389, 97), (413, 168)), 18971: ((402, 122), (426, 104)),
              18981: ((277, 7),)}
    returns = {18976: (393, 81), 18981: (312, 30)}
    bookends = {}
    for earlier, path in ((True, first), (False, last)):
        failures = []
        observations = 0
        for n, line in flight_views(path):
            if n < STOP or n >= 18986:
                if earlier:
                    bookends[n] = line
                else:
                    delta = cv.absdiff(bookends[n], line)
                    require(float(delta.mean()) < 1 and float((delta > 18).mean()) < .005,
                            f"Moved the support or the held splice at {n}")
                continue
            first_of_pair = n - (n-STOP) % 5
            key = n if n == first_of_pair+4 else first_of_pair
            for x, y, r, b, count in FLIGHT_SPANS[key]:
                found = spanning(line[y*6:b*6, x*6:r*6], -count)
                observations += 1
                if count != found:
                    failures.append((n, x, count, found))

            for x, y in ground.get(n, ()):
                value = float(line[y*6+1:y*6+5, x*6+1:x*6+5].mean())
                require(value > 165 if earlier else value < 145,
                        f"Check the open ground or the fence on {n} at {x}, {y}")
            if n in returns:
                x, y = returns[n]
                value = float(line[y*6+1:y*6+5, x*6+1:x*6+5].mean())
                require(value < 105 if earlier else value > 155,
                        f"Check the returning foot at {n}, {x}, {y}")

            if n == 18960:
                # The far heel is clipped here. The long inner end
                # has swung free and must stay separated from it.
                side = int((line[207*6:266*6, -6:] > 145).any(axis=1).sum())
                print(n, "far heel at the right edge", side)
                require(side == 0 if earlier else side >= 12*6,
                        "The closing edge followed the ankle")
            if 18961 <= n <= 18965:
                x, y = (448, 216) if n == 18965 else (456, 241)
                hook = line[y*6:(y+6)*6, x*6:(x+4)*6]
                require(int((hook < 52).sum()) >= 45 and float(hook.max()) < 145,
                        f"Lost the short ink hook or continued the light past it at {n}")
        print("First" if earlier else "Revised", observations, "flight sections,",
              len(failures), "failures")
        require(observations == 61, "Missing flight observations")
        if earlier:
            missed = {(n, x) for n, x, count, found in failures}
            required = {(18956, 400), (18960, 475), (18961, 438), (18966, 424),
                        (18971, 436), (18976, 381), (18976, 410), (18980, 368)}
            require(required <= missed, f"Missing flight counterexamples {required - missed}")
        else:
            require(not failures, f"Read the airborne toes and shins again {failures}")


def flight_pair(first, record, root, offsets):
    # The negative control is the actual gallop print. Its original
    # packet comparison above remains against the second screening.
    require(record["candidate"] == "c397abcc9893e27171f6744a48766d28f97bd0fd80eab47cae689bbd88d74fbc"
            and record["program"] == "82664fc18b21eeefdaa4828b559e4398f2727be624e73b37712ba4fec366712c",
            "Use the registered gallop and push-off for the first comparison")
    last, after = registered(outside(root))
    require(after["program"] != record["program"] and after["candidate"] != record["candidate"]
            and all(after[k] == record[k] for k in
                    ("before", "colour", "assignment", "intervals", "block")),
            "Use the same source, timing, colour and production settings for the flight")

    # Between those two prints the contact can only affect the final
    # two coding groups. The last three frames within the second group
    # share a drawing with w30 and are read separately after decoding.
    stable = [n-18111 for a, b in after["intervals"] if b <= STOP
              for n in range(a, b)]
    require(len(stable) == 840, "Unexpected flight coding boundaries")
    old, new = [sorted(packets(movie, "v:0"), key=lambda p: int(p["pts"]))
                for movie in (first, last)]
    require(len(old) == len(new) == 878, "Missing packets in the flight comparison")
    for n in stable:
        require(old[n]["data_hash"] == new[n]["data_hash"],
                f"Changed a protected packet before the flight at {18111+n}")
    print(len(stable), "unchanged packets before the two flight groups")
    errors = evaluate(last, 18111, 878, offsets, FIRST, STOP)
    require(not errors, f"Gallop or push-off changed on the flight print {errors[:5]}")
    check_flight(first, last)
    print("Registered flight", after["candidate"])


def main(args):
    earlier, before = registered(outside(args.earlier))
    require(before["candidate"] == EARLIER and before["program"] == PROGRAM
            and before["colour"] == COLOUR, "Use the preceding w29 depth print")
    offsets = photograph(outside(args.packet))
    pilots = ((SAMPLE, SAMPLE+20), (18931, STOP))
    wrong = []
    for a, b in pilots:
        wrong.extend(evaluate(earlier, 18111, 878, offsets, a, b, earlier=True))
    observed = {(f, box[0]) for f, box, expected, found in wrong if found < expected}
    missing = {(f, x) for f, xs in WITNESSES.items() for x in xs} - observed
    require(not missing, f"Failed to detect earlier losses at {sorted(missing)}")
    print("Earlier print rejected", len(wrong), "failed spans")
    if args.current:
        trial, now = registered(outside(args.current))
        require(now["program"] != before["program"] and now["candidate"] != EARLIER
                and all(now[k] == before[k] for k in
                        ("before", "colour", "assignment", "intervals", "block")),
                "The two w29 prints are not a matched pair")
        untouched(earlier, trial, before["intervals"])
        print("Registered print", now["candidate"])
        errors = evaluate(trial, 18111, 878, offsets, FIRST, STOP)
    else:
        print("Two native pilot intervals only")
        errors = []
        for sample, (a, b) in zip(args.sample, pilots):
            trial = outside(sample)
            print("Sample", a, b, sha(trial))
            errors.extend(evaluate(trial, a, b-a, offsets, a, b))
    for case in errors[:20]:
        print("inspect", *case)
    require(not errors, "Broken shaft, filled gap or missing tip")
    if args.flight:
        require(args.current, "The flight needs the complete first gallop print")
        release_photos(outside(args.packet))
        flight_pair(trial, now, args.flight, offsets)
    print("W29 measurements complete")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--earlier", type=Path, required=True, help="Previous prints root")
    p.add_argument("--packet", type=Path, required=True, help="Original w29 packet")
    p.add_argument("--flight", type=Path,
                   help="Additional print including the airborne feet, following --current")
    group = p.add_mutually_exclusive_group(required=True)
    group.add_argument("--current", type=Path, help="Revised prints root")
    group.add_argument("--sample", type=Path, nargs=2, metavar=("GALLOP", "PUSH"),
                       help="Native pilot clips [18801, 18821) and [18931, 18956)")
    main(p.parse_args())
