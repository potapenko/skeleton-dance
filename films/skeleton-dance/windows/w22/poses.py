"""Pose grouping and measurements on the unshifted 488 by 360 camera."""
from collections import defaultdict

import cv2 as cv
import numpy as np

from camera import FIRST, STOP, need, registration


def read_marks(path):
    data = np.loadtxt(path, dtype=np.float32)
    return {int(row[0]): row[1:].reshape(-1, 2) for row in data}


def pose(d):
    """The set-up contains holds and twos. Repeated sweeps have different openings."""
    for a, b in ((5389, 5395), (5395, 5397), (5397, 5399), (5399, 5401),
                 (5401, 5407), (5407, 5409), (5409, 5411), (5411, 5413),
                 (5413, 5418), (5479, 5481)):
        if a <= d < b:
            return a
    if 5425 <= d < 5443:
        return d - (d-5425) % 2
    if 5443 <= d < 5467:
        return 5431 + (d-5431)//2*2 % 12
    if d >= 5580:
        return d-96
    return d


def slide(frame, offset):
    # Measurements from multiple impressions of one cel. Never align
    # the candidate to the reference in an acceptance comparison.
    m = np.eye(2, 3, dtype=np.float32)
    m[:, 2] = -offset
    return cv.warpAffine(frame, m, (488, 360), flags=cv.INTER_CUBIC, borderMode=cv.BORDER_REPLICATE)


class Cast:
    def __init__(self, images, marks):
        self.images = images
        self.player = read_marks(marks / 'joints.txt')
        # The arms repeat after four drawings, the legs have a
        # different spread. Keep a distinct page even for the short roll.
        for k in (5569, 5570, 5571):
            self.player[k] = self.player[k-4].copy()
        self.partner = read_marks(marks / 'lower.txt')
        self.groups = defaultdict(list)
        self.delta, self.rest = {}, {}
        for d in range(FIRST, STOP+1):
            key = pose(d)
            self.groups[key].append(d)
            need(key in self.player, f'Missing player reading at {d}')
            delta, correlation = registration(images[d], images[key], (20, 12, 413, 216))
            need(correlation > .92, f'Check return {key} at {d}: {correlation:.3f}')
            _, lower = registration(images[d], images[key], (75, 184, 230, 310))
            need(lower > .86, f'Check lower pose {d}')
            self.delta[d] = delta
            if d >= 5425:
                # The hands and ribs stay braced even when a stick covers a vertebra.
                box = (227, 264, 476, 338)
                q, score = registration(images[d], images[5429], box)
                if score <= .88:
                    # Separately printed accents have their own linework. Use
                    # the matching contact exposure for them, in camera space.
                    for anchor in (5485, 5491, 5515, 5527, 5557):
                        r, fit = registration(images[d], images[anchor], box)
                        if fit > score:
                            q = r + registration(images[anchor], images[5429], box)[0]
                            score = fit
                need(score > .88, f'Check forefeet at {d}: {score:.3f}')
                self.rest[d] = q
        self.base = np.median(np.stack([slide(images[d], self.rest[d])
                                      for d in range(5425, 5467, 3)]), axis=0).astype('uint8')

    def exposure(self, key):
        return np.median(np.stack([slide(self.images[d], self.delta[d])
                                   for d in self.groups[key]]), axis=0).astype('uint8')
