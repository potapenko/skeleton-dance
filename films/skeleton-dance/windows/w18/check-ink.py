"""Check both joins and compare w18 with the fourth print at every repaired turn."""
import argparse
import csv
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryFile

import cv2 as cv
import numpy as np

from survey import read_source

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[3] / 'tests'))
from joins import check_row_ink, check_set
from measure import bands, measure, mono

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
CUTS = (0, 117, 243, 364, 488)
FIRST, STOP = 10846, 11496

# Cross each palm normal to its creases. The first and last samples can
# hit a cuff or the ground. Keep the marked interval in camera-pixel steps.
# The two left toes have a much weaker upper edge than their soles. On
# the right a separate return is legible above a distinct dark channel.
# Drawing, region, start and end, first and stop, negative level, light runs.
SECTIONS = (
    (4334, 'left-1', (13, 277), (13, 294), 0, 18, 125, 3),
    (4334, 'left-2', (134, 277), (134, 294), 0, 18, 125, 4),
    (4334, 'left-3', (259, 277), (259, 294), 0, 18, 125, 3),
    (4334, 'left-4', (376, 278), (376, 294), 0, 17, 105, 4),
    (4334, 'right-1', (98, 278), (112, 294), 1, 21, 125, 4),
    (4334, 'right-2', (219, 279), (231, 295), 7, 18, 105, 3),
    (4334, 'right-3', (344, 279), (357, 294), 0, 21, 120, 3),
    (4334, 'right-4', (460, 279), (474, 295), 1, 20, 108, 3),
    (4334, 'toe-1', (23, 324), (23, 335), 0, 11, 130, 1),
    (4334, 'toe-2', (141, 324), (141, 335), 0, 11, 130, 1),
    (4334, 'toe-3', (268, 324), (268, 335), 0, 11, 96, 2),
    (4334, 'toe-4', (448, 324), (448, 335), 2, 11, 86, 2),
    (4335, 'fist-1', (84, 261), (95, 278), 1, 19, 132, 4),
    (4335, 'fist-2', (201, 263), (213, 280), 2, 21, 130, 4),
    (4335, 'fist-3', (342, 267), (355, 284), 1, 19, 120, 4),
    (4335, 'fist-4', (459, 261), (472, 278), 1, 19, 97, 4),
)


def cuts(image, start, end, first, stop, level):
    count = 1+round(np.linalg.norm(np.subtract(start, end)))
    x, y = np.linspace(start, end, count, dtype=np.float32)[first:stop].T
    values = cv.remap(mono(image), x[None, :], y[None, :], cv.INTER_LINEAR)[0]
    return bands(values > level, 1)


def aligned(reference, projected, count):
    # The photographic spread differs from the pen. Compare the centre
    # of each separate stroke, in order, to within two camera units.
    return (len(reference) == len(projected) == count and
            all(abs(sum(a)-sum(b)) <= 4 for a, b in zip(reference, projected)))


def samples(path, count, tail=False, local=False):
    info = json.loads(subprocess.check_output([
        'ffprobe', '-v', 'error', '-threads', '1', '-protocol_whitelist', 'file',
        '-select_streams', 'v:0', '-show_entries', 'stream=width,height,nb_frames,r_frame_rate',
        '-of', 'json', path
    ], timeout=15))['streams'][0]
    frames = int(info['nb_frames'])
    if ((info['width'], info['height'], info['r_frame_rate']) != (2928, 2160, '60/1')
            or frames < count or (local and frames != STOP-FIRST)):
        raise ValueError('Use the original 60 Hz native print')
    second, skip = divmod(frames-count if tail else 0, 60)
    raw = subprocess.check_output([
        'ffmpeg', '-v', 'error', '-nostdin', '-xerror', '-threads', '1',
        '-filter_threads', '1', '-filter_complex_threads', '1', '-ss', str(second),
        '-protocol_whitelist', 'file', '-i', path, '-map', '0:v:0', '-an',
        '-vf', f'trim=start_frame={skip},scale=488:360:flags=area,format=bgr24',
        '-frames:v', str(count),
        '-threads:v', '1', '-fps_mode', 'passthrough', '-f', 'rawvideo', '-'
    ], timeout=60)
    return np.frombuffer(raw, np.uint8).reshape(count, 360, 488, 3)


def darkness(image, level):
    band = mono(image)[218:353]
    return [int(np.count_nonzero(band[:, l:r] < level)) for l, r in zip(CUTS, CUTS[1:])]


def save(folder, slot, images, prefix='join'):
    path = folder / f'{prefix}-{slot}.png'
    with path.open('xb') as f:
        ok, encoded = cv.imencode('.png', np.vstack(images))
        if not ok:
            raise RuntimeError('Incomplete join sheet')
        f.write(encoded.tobytes())


def selected(path, slots, stream):
    # Read by decoded frame number. Retain one camera frame in memory
    # at a time, even when comparing the turn in opposite directions.
    ordered = sorted(slots)
    keep = '+'.join(f'eq(n\\,{i})' for i in ordered)
    subprocess.run([
        'ffmpeg', '-nostdin', '-xerror', '-v', 'error', '-threads', '1',
        '-filter_threads', '1', '-filter_complex_threads', '1',
        '-protocol_whitelist', 'file', '-i', path, '-map', '0:v:0', '-an',
        '-vf', f'select={keep},scale=488:360:flags=area,format=bgr24',
        '-threads:v', '1', '-fps_mode', 'passthrough', '-f', 'rawvideo', '-'
    ], timeout=90, stdout=stream, check=True)
    stride = 360*488*3
    if stream.tell() != len(ordered)*stride:
        raise ValueError('Incomplete decoded sequence')

    def read(slot):
        stream.seek(ordered.index(slot)*stride)
        return np.frombuffer(stream.read(stride), np.uint8).reshape(360, 488, 3)
    return read


def right_ribs(image, ink=36):
    # The turning rib crosses this patch before the elbow clears it.
    # Count detached dark area separately from the real intercostal trough.
    y = mono(image)
    distance = cv.distanceTransform(np.uint8(y <= 120), cv.DIST_L2, 5)
    site = np.s_[140:148, 341:349]
    dark = y[site] < ink
    return (int(dark.sum()), int((y[site] > 120).sum()),
            int((dark & (distance[site] > 5)).sum()))


def turn(negative, exposure, old, new, sheets, visits):
    lost, failures, panels = [], [], []
    for centre in visits:
        for slot in range(centre-1, centre+2):
            frame = FIRST+slot
            original = cv.cvtColor(negative[exposure[frame]], cv.COLOR_GRAY2BGR)
            before, after = old(slot), new(slot)
            reading = right_ribs(original, 52)
            previous, updated = right_ribs(before), right_ribs(after)
            print(frame, 'turn (dark, light, remote)', reading, previous, updated)
            # In this eight-column patch one row of ivory is a lower
            # bound. A broad detached patch used to replace the last rib.
            if previous[2] > 8 or previous[1] < 8:
                lost.append(frame)
            if updated[2] > 8 or updated[1] < 8:
                failures.append(frame)
            if sheets:
                combo = cv.addWeighted(original, .5, after, .5, 0)
                panel = np.hstack([a[85:185, 253:385] for a in (original, before, after, combo)])
                panel = cv.resize(panel, None, fx=2, fy=2, interpolation=cv.INTER_CUBIC)
                cv.putText(panel, str(frame), (3, 15), cv.FONT_HERSHEY_SIMPLEX,
                           .42, (78, 220, 255), 1, cv.LINE_AA)
                panels.append(panel)
        if sheets and len(panels) == 6:
            save(sheets, FIRST+centre, panels, prefix='turn')
            panels.clear()
    if not {11115, 11155, 11195, 11235, 11418, 11458}.issubset(lost) or failures:
        raise ValueError(f'Inspect turning ribs. Lost in prior print {lost}, now {failures}')


def crossings(negative, exposure, controls, old, new, sheets):
    # As the turn reverses, the same exposed shoulder passes the bevel
    # eight times. A later return of the sternum is two columns farther right.
    lost, failures, panels = [], [], []
    for rule in controls:
        label = rule['name']
        x, y, r, b = rule['box']
        l, t = (x+r)//2-29, (y+b)//2-27
        for slot in rule['frames']:
            frame = FIRST+slot
            original = cv.cvtColor(negative[exposure[frame]], cv.COLOR_GRAY2BGR)
            before, after = old(slot), new(slot)
            previous, was = measure(original, before, rule)
            updated, now = measure(original, after, rule)
            if not was:
                lost.append((label, frame))
            if not now:
                failures.append((label, frame))
            print(frame, label, previous['source_pixels'], previous['print_pixels'],
                  '->', updated['print_pixels'])
            if sheets:
                combo = cv.addWeighted(original, .5, after, .5, 0)
                panel = np.hstack([a[t:t+54, l:l+58] for a in
                                   (original, before, after, combo)])
                panel = cv.resize(panel, None, fx=4, fy=4, interpolation=cv.INTER_CUBIC)
                cv.putText(panel, f'{frame}  {label}', (3, 15), cv.FONT_HERSHEY_SIMPLEX,
                           .42, (78, 220, 255), 1, cv.LINE_AA)
                panels.append(panel)
                if len(panels) == 6:
                    save(sheets, frame, panels, prefix='return')
                    panels.clear()
    if panels:
        save(sheets, frame, panels, prefix='return')
    if sum(key == 'shoulder-over-bevel' for key, _ in lost) != 8 or failures:
        raise ValueError(f'Inspect the shoulder, rib and crown returns. New failures {failures}')
    if any(('far-crown', frame) not in lost for frame in (10932, 10972, 11012)):
        raise ValueError('The earlier print lost the far crown on these three half-steps')


def clearances(negative, exposure, rules, previous, current, sheets):
    # These sites are smaller than the full palm sections. A single
    # speck can float in the gap without changing the finger count.
    checks = [r for r in rules if r['name'].startswith('lawn-')]
    if not checks:
        raise ValueError('Missing wrist and hip controls')
    old = samples(previous, len(current), local=True)
    rows = []
    for rule in checks:
        for i in rule['frames']:
            frame = FIRST+i
            src = cv.cvtColor(negative[exposure[frame]], cv.COLOR_GRAY2BGR)
            before, was = measure(src, old[i], rule)
            after, now = measure(src, current[i], rule)
            print(frame, rule['name'], before, '->', after)
            if was or not now or after['source_pixels']:
                raise ValueError(f"Revisit {rule['name']} at {frame}")
            if sheets:
                x, y, r, b = rule['box']
                x, y = (x+r)//2, (y+b)//2
                crop = np.s_[y-20:y+20, x-26:x+26]
                row = np.hstack([img[crop] for img in (src, old[i], current[i])])
                row = cv.resize(row, None, fx=6, fy=6, interpolation=cv.INTER_CUBIC)
                cv.putText(row, f"{frame}  {rule['name']}", (4, 16),
                           cv.FONT_HERSHEY_SIMPLEX, .45, (78, 220, 255), 1, cv.LINE_AA)
                rows.append(row)
    if rows:
        save(sheets, FIRST, rows, prefix='clearance')


def inspect(packet, left, prior, current, right, sheets, sixth=None):
    with (packet / 'timeline.csv').open() as f:
        exposure = {i: int(r['source_drawing']) for r in csv.DictReader(f)
                    for i in range(int(r['film_start']), int(r['film_stop']))}
    rules = json.loads((HERE / 'review.json').read_text())['checks']
    controls = [r for r in rules if r['name'].startswith('crouch-')]
    if not controls:
        raise ValueError('Missing low-row controls')
    old_fail, new_fail, rejected = [], [], []
    if sheets:
        sheets.mkdir()
    with read_source(packet) as original:
        for seam, neighbour in ((FIRST, left), (STOP, right)):
            entry = seam == FIRST
            count = max(6, 1+max(i for r in controls for i in r['frames'])) if entry else 5
            side = samples(neighbour, 5 if entry else 6, tail=entry)
            old = samples(prior, count, tail=not entry, local=True)
            new = samples(current, count, tail=not entry, local=True)
            rows = []
            if entry:
                ids = [exposure[seam+i] for i in range(-2, 6)]
                if ids != [4333, 4333, 4334, 4334, 4335, 4335, 4335, 4336]:
                    raise ValueError('Unexpected exposure at the low row')
                refs = [cv.cvtColor(original[k], cv.COLOR_GRAY2BGR) for k in range(4333, 4337)]
                rejected = check_row_ink([*side[-2:], *old[:6]], refs)
                strip = [*side[-2:], *new[:6]]
                new_fail.extend(check_row_ink(strip, refs))
                if sixth:
                    clearances(original, exposure, rules, sixth, new, sheets)
                for key, label, start, end, first, stop, level, expected in SECTIONS:
                    slot = ids.index(key)-2
                    line = (start, end, first, stop)
                    if label in ('toe-4', 'right-2'):
                        # At y324 and y325 a third run is grass above the
                        # silhouette. At the second wrist the oblique cut
                        # crosses the forearm and cuff before the fingers.
                        extended = (start, end, 0, stop)
                        print('With lawn' if label == 'toe-4' else 'With cuff',
                              cuts(original[key], *extended, level),
                              cuts(old[slot], *extended, 122),
                              cuts(new[slot], *extended, 122))
                    source = cuts(original[key], *line, level)
                    before = cuts(old[slot], *line, 122)
                    after = cuts(new[slot], *line, 122)
                    print(FIRST+slot, label, 'source', source, 'prior', before, 'current', after)
                    if len(source) != expected:
                        raise ValueError(f'Inspect the original section at {label}')
                    if not aligned(source, before, expected):
                        old_fail.append(label)
                    if not aligned(source, after, expected):
                        new_fail.append(label)
                for rule in controls:
                    for slot in rule['frames']:
                        scan = cv.cvtColor(original[exposure[FIRST+slot]], cv.COLOR_GRAY2BGR)
                        before, was = measure(scan, old[slot], rule)
                        after, now = measure(scan, new[slot], rule)
                        label = rule['name']
                        print(FIRST+slot, label, before, '->', after)
                        if not was:
                            old_fail.append(label)
                        if not now:
                            new_fail.append(label)
            else:
                strip = [*new[-2:], *side[:6]]
            new_fail.extend(check_set(strip, seam))
            end = count if entry else len(side)
            for i in range(-5, end):
                slot = seam + i
                if (i < 0) == entry:
                    a = b = side[i]
                else:
                    a, b = old[i], new[i]
                scan = cv.cvtColor(original[exposure[slot]], cv.COLOR_GRAY2BGR)
                if entry:
                    # Include the exposed set. The shared test above
                    # evaluates the change inside this band at the join.
                    print(slot, exposure[slot], 'negative', darkness(scan, 52),
                          'prior', darkness(a, 36), 'current', darkness(b, 36))
                if sheets:
                    pair = cv.addWeighted(scan, .5, b, .5, 0)
                    crop = slice(208, 353) if entry else slice(0, 360)
                    row = np.hstack([img[crop] for img in (scan, a, b, pair)])
                    cv.putText(row, str(slot), (4, 15), cv.FONT_HERSHEY_SIMPLEX,
                               .44, (65, 211, 255), 1, cv.LINE_AA)
                    rows.append(row)
                    if len(rows) == 5 or i+1 == end:
                        save(sheets, slot+1-len(rows), rows)
                        rows.clear()
        del old, new, side, strip, refs
        late = [r for r in rules if r['name'].startswith(('rib-', 'shoulder-over-', 'far-crown'))]
        visits = (268, 308, 348, 388, 573, 613)
        slots = {n for r in late for n in r['frames']}
        slots.update(i for n in visits for i in range(n-1, n+2))
        with TemporaryFile() as previous, TemporaryFile() as revised:
            old = selected(prior, slots, previous)
            new = selected(current, slots, revised)
            crossings(original, exposure, late, old, new, sheets)
            turn(original, exposure, old, new, sheets, visits)
    print('Rejected on the prior print', rejected, old_fail)
    known = {'fist-3', 'fist-4', 'crouch-teeth-4',
             'crouch-arc-2', 'crouch-arc-3', 'crouch-arc-4'}
    if len(rejected) != 8 or not known.issubset(old_fail) or new_fail:
        raise ValueError(f'Check earlier and new readings. New failures {new_fail}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('packet', 'left', 'prior', 'current', 'right'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--sixth', type=Path, help='Repeat the wrist and hip findings on pass six')
    parser.add_argument('--sheets', type=Path)
    inspect(**vars(parser.parse_args()))
