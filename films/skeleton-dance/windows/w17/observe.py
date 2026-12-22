"""Measure individual silhouettes. The projector never imports this module."""
import csv
import hashlib
import io
import subprocess
import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

SOURCE = '3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b'
PLANES = '02e7577fbd18f0dd406b459a59e1ebcecf8004fdbaaab626cb9cfc672b422f02'
CLOCK = '79f43958f460e0e1b88036fbf3e8368a886db9953d95c5758df0cbda3d3df367'


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'Changed {path.name}')
    return data


def decode(packet, target):
    checked(packet / '../source.webm', SOURCE)
    ticks = checked(packet / 'timeline.csv', CLOCK)
    rows = list(csv.DictReader(io.StringIO(ticks.decode('ascii'))))
    with target.open('xb') as out:
        subprocess.run(['ffmpeg', '-v', 'error', '-nostdin', '-xerror',
                        '-threads', '1', '-filter_threads', '1', '-filter_complex_threads', '1',
                        '-protocol_whitelist', 'file', '-i', packet / 'original.mkv',
                        '-map', '0:v', '-threads:v', '1', '-pix_fmt', 'gray',
                        '-fps_mode', 'passthrough', '-f', 'rawvideo', 'pipe:1'],
                       stdout=out, check=True, timeout=25)
    with target.open('rb') as f:
        if hashlib.file_digest(f, 'sha256').hexdigest() != PLANES:
            raise ValueError('Changed source drawings')
    return rows


def subject(drawing, dancer):
    """Cel cues only. The photograph still supplies position for every exposure."""
    d = drawing
    if 4071 <= d <= 4102:
        if dancer == 3 and d <= 4077:
            return -d  # Leader alone opens with the right wrist extended.
        delay = 8 * (1 - dancer)
        if d >= 4087 + delay:
            return min(4094, d - delay)
        if d >= 4078:
            return 4086
    if 4231 <= d <= 4302:
        d -= 257
    elif 4303 <= d <= 4325:
        d -= 256   # The first descent had an extra exposure of the crossed ankles.
    elif 4326 <= d <= 4333:
        d = 4326 + (d - 4326) % 4
    elif 4206 <= d <= 4230:
        d -= 64 + (d >= 4215)   # Double exposure at 4214.
    if 3981 <= d <= 4037:
        d = 3981 + (d - 3981) % 16
    elif 4109 <= d <= 4141 or 4173 <= d <= 4205:
        d = 4109 + (d - 4109) % 16
    elif 4149 <= d <= 4165:
        d = 4149 + (d - 4149) % 8
    return d


def relief(f):
    f = f.astype(np.float32)
    return f - cv.GaussianBlur(f, (13, 13), 1.9)


def peak(corr):
    """Subpixel registration of like poses, for the drawing desk only."""
    _, score, _, (x, y) = cv.minMaxLoc(corr)
    def delta(i, v):
        if not 0 < i < len(v)-1:
            return 0.
        return .5 * (v[i+1]-v[i-1]) / max(1.e-4, 2*v[i]-v[i+1]-v[i-1])
    return np.array([x + delta(x, corr[y]), y + delta(y, corr[:, x])]), score


def locate(a, b, centre, offset, radius, search):
    start = np.rint(centre).astype(int)
    expect = np.rint(offset).astype(int)
    extent = np.minimum(np.minimum(start, start+expect),
                        np.minimum([488, 360]-start, [488, 360]-start-expect)) - search
    w, h = np.minimum(radius, extent)
    if min(w,h) < 7:
        return offset, 0.
    x, y = start
    u, v = start + expect
    find = b[v-h-search:v+h+search, u-w-search:u+w+search]
    probe = a[y-h:y+h, x-w:x+w]
    pos, score = peak(cv.matchTemplate(find, probe, cv.TM_CCORR_NORMED))
    return pos + expect - search, score


class Source:
    """Coarse hand annotations locate joints, never a prior projection."""
    def __init__(self, raw, marks):
        self.movie = np.memmap(raw, mode='r', dtype='uint8', shape=(383,360,488))
        self.marks = {int(r[0]):r[1:].reshape(-1,2) for r in np.loadtxt(marks)}
        self.positions = {}
        self.group = {}
        for d in range(3974, 4335):
            b = relief(self.image(d))
            for j in range(4):
                k = subject(d,j)
                if k < 0:
                    delta, score = np.array([245.,0.]), 1.
                else:
                    guess = (-119,0,127,244)[j]
                    if 4070 <= d <= 4103 or d >= 4326:
                        guess = (-117,0,128,246)[j]
                    top = 200 if 4062 <= k <= 4089 or k >= 4326 else 74
                    delta, score = locate(relief(self.image(k)), b, (174,(344+top)//2),
                                          (guess,0),(52,(344-top)//2),10)
                if score < .27:
                    raise ValueError(f'Wrong action at {d}, performer {j+1}: {score}')
                self.positions[d,j] = delta, score
                self.group.setdefault((k,j),[]).append(d)

    def image(self,d):
        return self.movie[d-3963]

    def record(self,k,j):
        """Choose the clearest exposure of this dancer on this pose."""
        members = self.group[k,j]
        d = max(members, key=lambda a:self.positions[a,j][1])
        delta, score = self.positions[d,j]
        points = self.marks[k].copy()
        if j != 1 and k > 0:
            ref = relief(self.image(k))
            exposure = relief(self.image(d))
            for i, p in enumerate(points):
                p0 = p + ([0,20] if not i else np.zeros(2))
                local, quality = locate(ref,exposure,p0,delta, (16,16), 6)
                if quality > .48:
                    p += local-delta
        return d, delta, score, points
