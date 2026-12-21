"""Check the legible intervals of the lettering and lightning at native resolution."""

import csv
import sys
from pathlib import Path

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

# The region names establish where a missing opening has to be reported.
# Each seed is the expected centre of a distinct interior, not a sample of
# the stroke. Ignore sub-pixel pits at pointed joins. Do not pool two letters.
COUNTERS = {
    "Studio": [(150,29),(252,28),(269,26),(298,29),(314,29)],
    "Present": [(205,43),(227,45),(252,45)],
    "Article": [(241,65)],
    "First clef": [(92,107),(93,79),(102,104)],
    "Second clef": [(213,112),(217,86),(225,111)],
    "Symphony": [(294,90),(343,87)],
    "Name": [(147,166),(258,168),(305,167),(323,166)],
    "Underline and italic": [(116,236),(130,222),(169,223),(219,224),(324,224)],
    "Drawn by": [(87,254),(99,253),(111,254),(156,252),(156,256)],
    "Music by": [(387,252),(387,256)],
    "Artist": [(84,268),(84,275),(164,269)],
    "Composer": [(291,271),(306,269),(375,272)],
    "Recorded by": [(117,310),(141,311),(148,310),(155,311),(169,311),
                    (181,310),(181,312)],
    "Powers": [(223,297),(228,298),(243,298)],
    "Cinephone": [(237,307),(258,308)],
    "Copyright": [(178,336),(186,336),(202,336)],
}


def opening_centres(image, threshold, scale):
    count, _, stats, centres = cv.connectedComponentsWithStats(
        (image < threshold).astype('uint8'), connectivity=8)
    centres = (centres + .5) / scale
    area = stats[:, cv.CC_STAT_AREA] / scale**2
    return centres[(np.arange(count)>0) & (stats[:, 0]>0) & (area>=.54)]


def openings(gray, drawing, scale):
    # Local contrast follows the fade. Use separate exposure readings for
    # the card and the name, which remains after everything else is gone.
    def strip(top, bottom):
        return gray[top*scale:bottom*scale]
    name = strip(143,187)
    sources = {"Name": (143,name)}
    if drawing < 311:
        sources["Header"] = (15,strip(15,142))
        sources["Foot"] = (203,strip(203,345))
    for label, (top, view) in sources.items():
        low, high = np.percentile(view[::scale,::scale], [50,99.8])
        if high-low < 19:
            yield label + " contrast"
            continue
        centres = opening_centres(view, low+.40*(high-low), scale)
        centres[:,1] += top
        taken=set()
        for group, points in COUNTERS.items():
            for x,y in points:
                if not top <= y < top + view.shape[0]/scale:
                    continue
                offsets = np.hypot(centres[:,0]-x,centres[:,1]-y)
                order = np.argsort(offsets)
                if not len(order) or order[0] in taken or offsets[order[0]]>2.1:
                    yield f"{group} missing near {x},{y}"
                else:
                    taken.add(order[0])
        for j,(x,y) in enumerate(centres):
            if j not in taken:
                yield f"{label} extra near {x:.0f},{y:.0f}"


def fixed_details(gray, scale):
    # Count the staff only where all five lines are exposed. Measure
    # in native samples so that a gap between two fine lines survives.
    for x in (79,196,409):
        strip=gray[69*scale:122*scale,x*scale:(x+1)*scale]
        profile=strip.mean(axis=1)
        lit=profile>np.median(profile)+13
        start=np.flatnonzero(np.diff(np.r_[0,lit,0])==1)
        if len(start)!=5:
            yield f"Expected five staff lines at {x}"
    # The six unevenly spaced marks on the right are not a single logo.
    # A missing letter can leave the total area of the word plausible.
    boxes=(303,313,324,334,344,354,367)
    for j,(left,right) in enumerate(zip(boxes,boxes[1:])):
        word=gray[307*scale:315*scale,left*scale:right*scale]
        if np.count_nonzero(word>87)<scale**2*9:
            yield f"System letter {j+1} incomplete"


def branch_differences(source, print_frame):
    # Compare the positive core in both directions, relative to the
    # local sky. Report runs of missing ink, not single grain samples.
    def ridge(gray):
        return cv.subtract(gray,cv.medianBlur(gray,15))
    first, second = ridge(source),ridge(print_frame)
    for left,right,reason in ((first,second,"Missing"),(second,first,"Extra")):
        distance=cv.distanceTransform(np.uint8(right<19),cv.DIST_L2,5)
        away=(left>39)&(distance>3.)
        count,_,stats,_=cv.connectedComponentsWithStats(away.astype('uint8'))
        for k in range(1,count):
            if stats[k,4]>=6:
                x,y=stats[k,:2]
                yield f"{reason} branch at {x},{y}"


def movie(path):
    cap=cv.VideoCapture(str(path),cv.CAP_FFMPEG,
                        [cv.CAP_PROP_N_THREADS,1,cv.CAP_PROP_HW_ACCELERATION,
                         cv.VIDEO_ACCELERATION_NONE])
    if not cap.isOpened():
        raise RuntimeError(f"Cannot decode {path.name}")
    return cap


def inspect(packet, picture):
    with (packet/"timeline.csv").open() as rows:
        schedule = [row for row in csv.DictReader(rows) if row["ownership"]=="owned"]
    if len(schedule)!=449:
        raise ValueError("Expected the opening and storm packet")
    reference,render=movie(packet/"original.mkv"),movie(picture)
    errors={}
    def log(issue,n):
        if issue not in errors:
            errors[issue]=[n,n,0]
        errors[issue][1]=n
        errors[issue][2]+=1
    count=0
    try:
        for i,row in enumerate(schedule):
            if int(row["source_drawing"])!=i or int(row["film_start"])!=count:
                raise ValueError("Incomplete reference clock")
            ok,base=reference.read()
            if not ok:raise ValueError("Reference ended early")
            src=cv.cvtColor(base,cv.COLOR_BGR2GRAY)
            while count<int(row["film_stop"]):
                ok,img=render.read()
                if not ok:raise ValueError("Picture ended early")
                scale=img.shape[0]//360
                if scale<2 or img.shape[:2]!=(360*scale,488*scale):
                    raise ValueError("Wrong camera grid")
                gray=cv.cvtColor(img,cv.COLOR_BGR2GRAY)
                del img
                # At 3 and 374 the source has only a trace. The camera
                # checks cover those onsets separately. The large name
                # and small inscription have different release times.
                if 4<=i<374:
                    for issue in openings(gray,i,scale):
                        log(issue,count)
                if 12<=i<300:
                    for issue in fixed_details(gray,scale):
                        log(issue,count)
                if i in (430,432,433,435,437,440):
                    view=cv.resize(gray,(488,360),interpolation=cv.INTER_AREA)
                    for issue in branch_differences(src,view):
                        log(issue,count)
                count+=1
        if count!=1124 or render.grab():
            raise ValueError("Wrong length")
    finally:
        render.release()
        reference.release()
    print(picture.name, count, "frames,",len(errors),"local findings")
    for label,(first,last,total) in errors.items():
        print(f"{label} from {first} to {last}, {total} samples")
    return bool(errors)


if __name__=="__main__":
    if len(sys.argv)!=3:
        raise SystemExit("check-ink.py PACKET PICTURE")
    raise SystemExit(inspect(*map(Path,sys.argv[1:])))
