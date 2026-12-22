"""Local regression probes for section 26 and section 27, on the film clock.

Compare one rejected print and the actual candidate without translating a crop.
Run the same colour and movement checks on both. The command never writes a
verdict into the review packet.
"""
import argparse
from collections import defaultdict
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from compare import decode, frame
from packet import ExposureSheet, START, STOP
from gaze import eye
from rooster import scan


def runs(a):
    starts, ends = np.flatnonzero(np.diff(np.r_[0, np.asarray(a, 'i1'), 0])).reshape(-1,2).T
    return list(zip(starts.tolist(), ends.tolist()))


def pencil(camera, probe):
    marks = (6925, 7033, 7054, 7062, 7092, 7104, 7145, 7195)
    plan = ''.join(f'{camera.at[n]} {n} 0 {camera.at[n+1]-camera.at[n]}\n' for n in marks)
    raw = subprocess.check_output([probe,'720','1'], input=plan.encode(), timeout=35)
    data = np.frombuffer(raw,'u1').reshape(len(marks),720,976,4)
    pencil = {n:cv.resize(view[:,:,0], (488,360), interpolation=cv.INTER_AREA)
              for n,view in zip(marks,data)}

    # Every selection is fixed on the camera. Background gray is 137.
    findings = {}
    def require(name, ok, readout):
        print(name, readout)
        if not ok:
            findings[name] = readout

    end = np.count_nonzero(pencil[7033][36:70,290:331] > 155)
    require('raised club',end > 255, int(end))
    # Only a single arm, without a parallel strip of lawn.
    doubled = [y for y in range(178,224) if len(runs(pencil[7033][y,228:279] > 155)) > 1]
    require('arm return', not doubled, doubled)
    # The light cap behind the two wrists must belong to the set.
    stone = np.count_nonzero(pencil[7062][49:63,285:313] > 155)
    require('stone exclusion',stone == 0,int(stone))
    for x in (91,253):
        strip = pencil[7104][4:37,x]
        reference = camera[7104][4:37,x]
        src, actual = runs(reference > 100), runs(strip > 145)
        require(f'fingers at {x}',len(src) == len(actual) == 4 and
                np.max(np.abs(np.subtract(src,actual))) <= 2,(src,actual))
    # No bright flecks may be attached to the grass below the open bill.
    spots = np.count_nonzero(pencil[7195][107:151,267:331] > 155)
    require('clean throat', not spots,int(spots))
    return findings


def profile(image, rows, cols):
    view = image[rows, cols].astype('f')
    # Average along the light, then compare opposing 4-pixel bands.
    line = np.mean(view, axis=1)
    return float(np.abs(line[4:]-line[:-4]).max()),float(np.std(view-line[:,None,:]))



def leg_gap(y, left, right):
    """Check the vertical support across the dark knee and pale lower leg."""
    view = y[242:325, left:right]
    _, labels, _, _ = cv.connectedComponentsWithStats((view > 147).astype("u1"))
    white = np.unique(labels[-2:])
    white = white[white > 0]
    if not len(white):
        return 100
    rows, xs = np.nonzero(np.isin(labels, white))
    shin = int(rows.min())
    cx = int(np.median(xs[rows < rows.min()+3]))
    # The knee can incline away from the planted toe. Adjacency to
    # the next scan is required, not a straight vertical centreline.
    above = view[:shin-1] < 34
    _, ids, stats, _ = cv.connectedComponentsWithStats(above.astype('u1'))
    labels = np.unique(ids[-4:,max(cx-6,0):cx+7])
    return min([int(stats[i,1]) for i in labels if i] or [shin])



def eye_track(camera):
    # The original eye supplies positions. A turning socket and the
    # raised lid are separate exposures and have no persistent oval.
    targets = {}
    for n in range(7120, 7194):
        image = camera[n]
        fields, _ = scan(n, image)
        aperture, radius, _, pupil, _, _ = eye(n, image, fields["comb"])
        targets[camera.at[n]] = (pupil, aperture, radius)
    track = {}
    keys = sorted(targets)
    for a, b in zip(keys, keys[1:]):
        for f in range(a, b):
            u = (f-a)/(b-a)
            track[f] = [(1.-u)*v+u*w for v,w in zip(targets[a],targets[b])]
    return track


def contact_failures(image):
    """Three separate streaks at each planted contact, viewed at camera scale."""
    errors = []
    for name, x, top, end in (("fingers below jaw",423,312,329),("spread toes",97,290,308)):
        if len(runs(image[top:end,x] > 145)) != 3:
            errors.append(name)
    return errors


def check_prior_contact(movie):
    counts = defaultdict(int)
    with decode(movie) as reader:
        for _ in range(240):
            for name in contact_failures(cv.cvtColor(frame(reader),cv.COLOR_BGR2GRAY)):
                counts[name] += 1
    print("Rejected support drawing", dict(counts))
    if not all(counts[key] for key in ("fingers below jaw","spread toes")):
        raise ValueError("The old print must expose both missing finger and toe divisions")



def fold_failures(slot, gray):
    """Use the moving foot's new bearing after the clubs leave the palms."""
    bad = []
    def require_three(name, x, y, stop):
        if len(runs(gray[y:stop,x] > 145)) != 3:
            bad.append(name)

    if 17570 <= slot < 17587:
        require_three('fingers opening below jaw',423,323,340)
    if 17570 <= slot < 17645:
        require_three('planted left toes during collapse',95,288,310)
    if 17570 <= slot < 17615 or 17625 <= slot < 17810:
        require_three('right toes beyond club',210,297,312)
    # The top toe becomes a narrow overlapping strip while turning.
    # Read the expanded fan again once the foot has slid out to the left.
    if 17705 <= slot < 17810:
        require_three('left toes after lift',55,289,310)
    return bad


def check_prior_fold(movie):
    counts = defaultdict(int)
    with decode(movie) as reader:
        for slot in range(START,17810):
            gray = cv.cvtColor(frame(reader),cv.COLOR_BGR2GRAY)
            for name in fold_failures(slot,gray):
                counts[name] += 1
    print('Rejected contacts after buckle', dict(counts))
    if len(counts) != 4:
        raise ValueError('The old print should expose the lost hand and toe strokes')


def wrist_space(slot, gray):
    """Measure across the ink between the rising far wrist and the grip."""
    x,y = {17695:(342,278),17696:(343,266),17697:(344,254),17698:(346,242)}[slot]
    tile = gray[y-41:y+49,x-60:x+54]
    count, ids, stats, _ = cv.connectedComponentsWithStats((tile>144).astype('u1'))
    arm = [i for i in range(1,count) if stats[i,1]<3 and stats[i,3]>18 and stats[i,0]<62]
    if not arm:
        return float('inf')
    first = max(arm,key=lambda i:stats[i,4])
    end = stats[first,1]+stats[first,3]
    distance = cv.distanceTransform((ids!=first).astype('u1'),cv.DIST_L2,5)
    fingers = ids[end-6:,42:83]
    gap = distance[end-6:,42:83][(fingers>0)&(fingers!=first)]
    return float(gap.min()) if gap.size else float('inf')


def lift_failures(slot, gray):
    """The wrist passes the ribs, the fingers turn and both forearms hang."""
    failures = []
    if 17695<=slot<=17698 and wrist_space(slot,gray)>4:
        failures.append('wrist above loaded grip')
    if slot==17703:
        for y in (309,312,315):
            if len(runs(gray[y,350:389]>145))!=2:
                failures.append('two turning fingertips')
                break
    if slot==17705:
        if np.max(gray[202:226,353:357])>128:
            failures.append('lawn between forearms')
        if len(runs(gray[262,328:371]>145))!=8:
            failures.append('first hanging finger groups')
    if slot==17708:
        if len(runs(gray[229,300:346]>145))!=8:
            failures.append('second hanging finger groups')
    if slot==17713 and np.count_nonzero(gray[78:95,84:111]>145)<100:
        failures.append('forearm beyond elbow')
    if slot in (17708,17713) and np.any(gray[78:92,235:247]>153):
        failures.append('light from the trunk on actor')
    if slot==17713 and np.any(gray[60:67,198:211]>153):
        failures.append('light from the stone on actor')
    return failures


def check_prior_tree(movie):
    with decode(movie) as reader:
        reader.seek((17708-START)*488*360*3)
        failures = {}
        for slot in range(17708,17714):
            gray = cv.cvtColor(frame(reader),cv.COLOR_BGR2GRAY)
            failures[slot] = lift_failures(slot,gray)
    print('Rejected reflections',failures[17708],failures[17713])
    if (not all('light from the trunk on actor' in failures[f] for f in (17708,17713))
            or 'light from the stone on actor' not in failures[17713]):
        raise ValueError('The ninth print should show both lighting errors')


def projection(movie, track):
    errors = defaultdict(list)
    fields = defaultdict(list)
    held = None
    previous = None
    peak = (0, 0)
    with decode(movie) as reader:
        for slot in range(START, STOP):
            img = frame(reader)
            y = cv.cvtColor(img,cv.COLOR_BGR2GRAY)
            if slot < 17570:
                for name in contact_failures(y):
                    errors[name].append(slot)
            elif slot < 17810:
                for name in fold_failures(slot,y):
                    errors[name].append(slot)
                for name in lift_failures(slot,y):
                    errors[name].append(slot)
                if 17618<=slot<17698:
                    # The back finger is visible but under the bent one.
                    # Read the interior of the narrow return independently
                    # of the bright ribs above the lawn.
                    dim = y[342:348,363:370].max(axis=0)
                    if not 76 <= np.median(dim) <= 157:
                        errors['shaded return under hand'].append(slot)
            if 17760 <= slot < 17810:
                for x in (91,253):
                    fingers = runs(y[4:37, x] > 135)
                    if len(fingers) != 4:
                        errors[f'raised fingers at x={x}'].append(slot)
                if held is None:
                    held = y.copy()
                drift = cv.absdiff(y, held)
                if np.mean(drift) > 1.25:
                    errors['hold drift'].append(slot)
            if 17810 <= slot < 17841:
                fields['dawn'].append((*profile(img,slice(63,212),slice(184,212)),slot))
            if slot >= 17908:
                for side,l,r in (("left",149,211),("right",211,265)):
                    if leg_gap(y,l,r)>1:
                        errors[f'broken {side} shin'].append(slot)
            if slot in track:
                pupil, aperture, _ = track[slot]
                x, r = np.floor(pupil).astype(int)
                u, v = np.floor(aperture).astype(int)
                if np.count_nonzero(y[r-3:r+4,x-3:x+4] < 84) < 14:
                    errors["lost near pupil"].append(slot)
                if np.count_nonzero(y[v-8:v+9,u-9:u+9] > 177) < 24:
                    errors["lost near aperture"].append(slot)
            if 17938 <= slot < 17959:
                fields['breast'].append((*profile(img,slice(155,221),slice(195,241)),slot))
                if np.max(y[85:93,208:211]) > 100:
                    errors['enclosed pupil'].append(slot)
            if 18093 <= slot < 18111:
                # Three puffs are separated by a light core at four heights.
                for x,y0 in ((275,153),(318,119),(355,92),(384,76)):
                    if np.count_nonzero(y[y0-10:y0+11,x-7:x+8] > 158) < 15:
                        errors[f'shaft near {x}'].append(slot)
            if previous is not None and slot != 17810:
                peak = max(peak,(float(cv.absdiff(previous,y).mean()),slot))
            previous = y
    print(movie.name, 'largest step within shots',peak)
    for field, rows in fields.items():
        print(field, 'worst four-row change and transverse deviation',max(rows),max(rows,key=lambda x:x[1]))
    for name, slots in errors.items():
        print(name,'first', slots[0],'last', slots[-1], 'count',len(slots))
    return set(errors)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('packet',type=Path)
    cli.add_argument('probe',type=Path)
    cli.add_argument('--prior-contact',type=Path)
    cli.add_argument('--prior-fold',type=Path)
    cli.add_argument('--prior-tree',type=Path)
    cli.add_argument('--earlier',type=Path)
    cli.add_argument('--picture',type=Path)
    args = cli.parse_args()
    with ExposureSheet(args.packet) as camera:
        failures = set(pencil(camera,args.probe))
        if args.picture is not None:
            track = eye_track(camera)
    if args.prior_contact is not None:
        check_prior_contact(args.prior_contact)
    if args.prior_fold is not None:
        check_prior_fold(args.prior_fold)
    if args.prior_tree is not None:
        check_prior_tree(args.prior_tree)
    if args.picture is not None:
        if args.earlier is None:
            cli.error('Compare against the original baseline')
        old = projection(args.earlier, track)
        if not {'raised fingers at x=91','raised fingers at x=253'} <= old:
            failures.add('could not detect both missing hands on the earlier print')
        failures.update(projection(args.picture, track))
    if failures:
        raise SystemExit('Revisit '+', '.join(sorted(failures)))


if __name__ == '__main__':
    main()
