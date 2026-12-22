"""Measure w27 on the original 488 x 360 plane. Never used by the projector."""
import csv
import hashlib
import json
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

FIRST, STOP = 6697, 6925
W, H = 488, 360
MASTER = '3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b'
NEGATIVE = '8f28b96b5fcd41bb9bce1c989d8a11fe1f048dd3aa20d11534ac35a54eab6185'


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


# Pin the hand survey separately from the common negative. The source
# package contains no private figure paths or manual control sheets.
SURVEY = {
    'gestures.txt': '47110fd603ab54143fb0a7a6b2f670a25893b07cd97ebf11db11a43684d3eee6',
    'stations.txt': '428d803404290b954f5a3b17ff89eb7e44410b161f22d98e0c5cc1a4bb88c1f9',
    'regions.txt': '12c4179b96862a6269e4b3b3db39821f8cccca4b79a6870db8b93a066f59627a',
    'braces.txt': 'daa402dc9f8cc532185bdeae60dd2eb2b63909ad22e5360ff718aec0baff9b39',
    'ridges.txt': '1a4c641bd3dd324a9df05ce013dc17a21980060caae249dd1d77d592ef62f781',
    'accents.txt': '7b56c2a81c3453b6eecbeed81420e3ceec44cf33f27b406648807e18a4e08cbb',
}


def check_survey(study):
    for name, expected in SURVEY.items():
        if digest(study / name) != expected:
            raise ValueError(f'Changed w27 survey file: {name}')


def load(packet):
    contract = json.loads((packet / 'packet.json').read_text())
    if contract['window']['source'] != MASTER or contract['planes'] != NEGATIVE:
        raise ValueError('Expected the registered w27 camera samples')
    for file in ('original.mkv', 'timeline.csv'):
        if digest(packet / file) != contract['files'][file]:
            raise ValueError('Changed private reference')
    with (packet / 'timeline.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    ticks = {int(row['source_drawing']): int(row['film_start']) for row in rows}
    if ticks[FIRST] != 16759 or ticks[STOP] != 17330:
        raise ValueError('Wrong time origin')
    # Read the FFV1 camera negative in presentation order, without resampling.
    import tempfile
    stream = tempfile.TemporaryFile()
    subprocess.run([
        'ffmpeg', '-nostdin', '-v', 'error', '-threads', '1', '-filter_threads', '1',
        '-filter_complex_threads', '1', '-protocol_whitelist', 'file', '-i',
        packet / 'original.mkv', '-map', '0:v:0', '-an', '-vf', 'format=gray',
        '-fps_mode', 'passthrough', '-threads:v', '1', '-f', 'rawvideo', 'pipe:1'
    ], stdout=stream, check=True, timeout=60)
    stream.seek(0)
    if hashlib.file_digest(stream,'sha256').hexdigest() != NEGATIVE:
        raise ValueError('Wrong decoded camera plane')
    planes = np.memmap(stream,mode='r',dtype=np.uint8,shape=(len(rows), H, W))
    stream.close()
    return dict(zip(ticks, planes, strict=True)), ticks


def guides(path):
    """Rough observation points identify the two sticks through crossings."""
    poses = {}
    for row in path.read_text().splitlines():
        if not row or row.startswith('#'):
            continue
        n, *points = row.split()
        if points[0] != '.':
            near = list(map(int, points[:10]))
            points = points[10:]
        else:
            points = points[1:]
        if points:
            far = list(map(int, points))
        poses[int(n)] = np.array(near + far, np.float32).reshape(8, 2)
    # Only search on a repeat where the same action was observed in w27.
    # Each exposure still supplies its own contours and position.
    for n in range(FIRST, STOP + 1):
        if n not in poses:
            earlier = n - 48 if 6753 <= n <= 6787 else n - 72 if 6793 <= n <= 6808 else n - 1
            poses[n] = poses[earlier].copy()
    return poses


def register(image, reference, box, radius=6):
    """Measure translation of a small fixed landmark, including subpixel weave."""
    x, y, r, b = box
    patch = reference[y:b, x:r]
    around = image[y-radius:b+radius, x-radius:r+radius]
    scores = cv.matchTemplate(around, patch, cv.TM_CCOEFF_NORMED)
    _, score, _, (u, v) = cv.minMaxLoc(scores)

    def centre(seq, i):
        if i == 0 or i + 1 == len(seq):
            return i - radius
        a, m, c = map(float, seq[i-1:i+2])
        return i - radius + .5 * (c-a) / max(1e-6, 2*m-a-c)

    return np.array([centre(scores[v], u), centre(scores[:, u], v)]), score


def on_plane(points, thickness=1, closed=False):
    result = np.zeros((H, W), np.uint8)
    q = np.rint(points).astype(np.int32)
    if closed:
        cv.fillPoly(result, [q], 1)
    else:
        cv.polylines(result, [q], False, 1, thickness)
    return result


def stations(path):
    lines = [line for line in path.read_text().splitlines() if line and not line.startswith('#')]
    for i in range(0, len(lines), 4):
        start, sample, mount = map(int, lines[i].split())
        top, chest, skull = [np.fromstring(line, sep=' ').reshape(-1, 2)
                             for line in lines[i+1:i+4]]
        yield start, sample, mount, top, chest, skull[0]


def exposure(f):
    # Measure the camera gain on the light player. The partner is painted
    # a darker grey even when the two bones meet.
    return np.percentile(f[53:116, 157:264], 98)


def locate(f, poses, top, dim, head):
    """Local line contrast separates the cels from ground of similar value."""
    arm = poses
    x = np.arange(W, dtype=np.float32)[None, :]
    y = np.arange(H, dtype=np.float32)[:, None]
    paper = float(exposure(f))
    grey = f.astype(np.float32)
    zone = on_plane(np.vstack((top, [[493, 335], [220, 335], [212, 240]])), closed=True)
    value = paper - np.clip((x-178)*.115, 0, 40)
    # Only the player and the guided chain from shoulder to stick.
    allowed = on_plane(np.array([(72, 318), (50, 242), (74, 191), (99, 168),
                                (121, 86), (151, 45), (230, 42), (272, 71),
                                (268, 132), (200, 177), (203, 225), (235, 264),
                                (222, 298), (226, 318)]), closed=True)
    allowed |= on_plane(arm[:5], 39)
    if arm[-1, 0] > 0:
        allowed |= on_plane(np.vstack(([211, 115], arm[5:])), 39)
        allowed |= on_plane(arm[6:7].repeat(2, axis=0), 55)
    allowed[:105, 270:345] &= on_plane(arm[:5], 22)[:105, 270:345] | on_plane(arm[5:], 19)[:105, 270:345]
    allowed[230:, 228:] = 0
    allowed |= on_plane(arm[2:5], 39)
    allowed |= on_plane(arm[6:], 24)
    if arm[-1, 0] == 0:
        allowed[:120, 270:] = 0
    # The end of the stick covers the spine. Its lighter cel has
    # its own threshold even where they touch.
    near = on_plane(arm[3:5], 19) | on_plane(arm[6:], 21)
    allowed &= (1-zone) | near | ((x<230)&(y>240)&(y<291)).astype(np.uint8)
    allowed[:20, :100] = 0
    # A thin ink stroke at a finger or tooth can have a lifted minimum
    # even where its two banks are equally bright. Work on the small scale
    # of the photographed line. Do not smooth across these minima.
    # The far arm darkens on only the first of the two crown taps.
    # Lower the envelope only on its measured arc.
    level = np.full((H,W), .665*paper, np.float32)
    if dim:
        faded = on_plane(np.vstack(([225, 121], arm[5:])), 27)
        level[faded>0] = .49*paper
    # Avoid losing the narrow blade and the outer hand in the vignette.
    level -= (x>352)*6
    level -= ((x>=219)&(x<267)&(y>91)&(y<146))*11
    hx,hy = head
    # The double ridge between the sockets and nose is pale but much
    # thinner than the bone of the brow. Use the local white top hat to
    # preserve it even through the softer first exposure.
    field = grey-level
    aperture = ((x>=hx-13)&(x<=hx+23)&(y>=hy+10)&(y<=hy+34))
    chin = ((x>=hx-21)&(x<=hx+24)&(y>=hy+25)&(y<=hy+52))
    field[chin]=grey[chin]-paper*.566
    ridge = cv.morphologyEx(grey,cv.MORPH_TOPHAT,cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
    field[aperture] = np.maximum(grey[aperture]-.51*paper,ridge[aperture]-43)
    if arm[-1,0] == 385:
        field[99:119,369:408] = grey[99:119,369:408]-.535*paper
    crest = grey - paper*.84 + np.clip((x-261.)*.15,0,25)
    crest[(x>262)&(x<354)&(y<140)] -= 5
    if arm[-1,0] == 385:
        crest[99:119,369:408] += 42
    if dim:
        crest[faded>0] = grey[faded>0] - paper*.59
    return field, allowed, crest


def islands(field, allowed, crest, scale=4):
    """Measure material islands at subpixel precision for the film ink."""
    crop = np.s_[0:330,40:488]
    surface = cv.resize(field[crop].astype(np.float32), None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    area = cv.resize(allowed[crop], surface.shape[::-1], interpolation=cv.INTER_NEAREST)
    bright = np.uint8(surface>0)
    del surface
    _, labels, stats, _ = cv.connectedComponentsWithStats(bright, connectivity=4)
    seeds = cv.resize(np.uint8(crest[crop]>0), area.shape[::-1], interpolation=cv.INTER_NEAREST)
    mass = np.zeros(len(stats), np.int64)
    cover = np.zeros(len(stats), np.int64)
    for y in range(0, labels.shape[0], 64):
        mass += np.bincount(labels[y:y+64][seeds[y:y+64]>0], minlength=len(stats))
        cover += np.bincount(labels[y:y+64][area[y:y+64]>0], minlength=len(stats))
    size = stats[:, cv.CC_STAT_AREA]
    keep = (cover > size * .59) & (mass > size*.11) & (size >= scale**2 * 2.8)
    keep[0] = False
    output = keep[labels].astype('uint8')
    return output, np.array([40, 0]), scale


def paths(mask, offset, scale):
    """Subpixel closed loops. Preserve nesting and stroke-end corners."""
    outlines, relations = cv.findContours(mask, cv.RETR_CCOMP, cv.CHAIN_APPROX_SIMPLE)
    if not outlines:
        raise ValueError('A visible subject is missing')
    groups = []
    for i in range(len(outlines)):
        if relations[0, i, 3] != -1:
            continue
        group = []
        k = i
        while k >= 0:
            path = outlines[k]
            if abs(cv.contourArea(path)) > scale * scale * .24:
                points = cv.approxPolyDP(path, .22*scale, True)[:, 0]
                if len(points) >= 3:
                    group.append((points+.5)/scale + offset)
            k = relations[0, k, 2 if k == i else 0]
        if group:
            groups.append(group)
    return groups


def foot_controls(f):
    """Read the two knee extrema and their independent flexion."""
    knee = f[238:281, 60:232]
    bright = (knee > exposure(f)*.8)
    left = np.where(bright[:, :63])
    right = np.where(bright[:, 136:172])
    # The outside lobes give a less ambiguous height than the two
    # diagonal shafts immediately above and below the hinge.
    a, b = left[1].min(), right[1].max()
    ya = np.mean(left[0][left[1] <= a+4])
    yb = np.mean(right[0][right[1] >= b-4])
    return np.array([[60+a+8, 238+ya], [196+b-7, 238+yb]])


def locate_crown(f):
    """Measure the crown independently of the crossing forearm."""
    img = f[38:120, 140:273]
    y, x = np.where(img > exposure(f)*.88)
    v = y.min()
    rows = img[v:v+26].astype(np.float32)
    light = np.sum(rows > exposure(f)*.81, axis=0)
    xx = np.flatnonzero(light>14)
    return np.array([140 + .5*(xx.min()+xx.max()), 38+v+28])


def posture(n):
    # The upper pose and the legs have separate held intervals.
    if 6697 <= n <= 6705:
        return 6702
    if 6743 <= n <= 6751:
        return 6746
    if 6877 <= n <= 6889:
        return 6883
    return n
