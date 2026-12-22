"""Read only the supplied FFV1 negatives. Keep all measurements private."""
from pathlib import Path
from tempfile import TemporaryDirectory
import csv
import hashlib
import subprocess as sp

import cv2 as cv
import numpy as np

from action import pose_number, guides
from accents import recover, tune, reject, resolve, refine, extend, clear

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
DIGEST = "732e90f7b23db042f531faa2fefbd93174558cecd07b331c7e73d7cd99dce246"
FILES = {"original.mkv": "01a411d018c9607ef69811cf32d18fbb535723a8b113f82e0396cbb1f675d019",
         "timeline.csv": "ac31095b70cffca48fbee6c632a59ea465de8c09161d3164f6d5c40f1874a86d"}
WIDTH, HEIGHT = 488, 360


def exposures(packet,archive):
    for name, digest in FILES.items():
        with (packet/name).open("rb") as file:
            if hashlib.file_digest(file, "sha256").hexdigest() != digest:
                raise ValueError("Unexpected " + name)
    with (packet/"timeline.csv").open() as f:
        times = {int(row["source_drawing"]): int(row["film_start"]) for row in csv.DictReader(f)}
    if (times[5134], times[5389]) != (12848,13486):
        raise ValueError("Wrong clock")
    cmd = ["ffmpeg","-nostdin","-v","error","-xerror","-threads","1",
           "-filter_threads","1","-filter_complex_threads","1","-protocol_whitelist","file",
           "-i",str(packet/"original.mkv"),"-an","-fps_mode","passthrough",
           "-threads","1","-f","rawvideo","-pix_fmt","gray","-"]
    digest = hashlib.sha256()
    groups = {}
    with sp.Popen(cmd, stdout=sp.PIPE) as p:
        for n in range(5122,5401):
            buf = p.stdout.read(WIDTH*HEIGHT)
            digest.update(buf)
            if 5134 <= n < 5389:
                path=archive/f"scan-{n}.png"
                if not cv.imwrite(str(path),np.frombuffer(buf,np.uint8).reshape(HEIGHT,WIDTH)):
                    raise OSError("Could not retain the current negative")
                groups.setdefault(pose_number(n),{})[n] = path
        if p.stdout.read(1) or p.wait(timeout=8) or digest.hexdigest() != DIGEST:
            raise ValueError("Wrong source samples")
    return times, groups


def locate(source, other):
    # Find the peg displacement between homologous cels. The fit is made
    # on high frequencies in the centre, not on the moving background.
    def edge(a):
        b = a[:,80:401].astype(np.float32)
        return cv.GaussianBlur(b,(3,3),.55) - cv.GaussianBlur(b,(11,11),2.3)
    a,b = edge(source), edge(other)
    warp = np.eye(2,3,dtype=np.float32)
    _,_,_,(x,y) = cv.minMaxLoc(cv.matchTemplate(b,a[8:-8,8:-8],cv.TM_CCOEFF_NORMED))
    warp[:,2] = x-8,y-8
    quality, mat = cv.findTransformECC(a,b,warp,cv.MOTION_TRANSLATION,
                         (cv.TERM_CRITERIA_EPS|cv.TERM_CRITERIA_COUNT,35,.00001),None,3)
    if quality < .48 or max(abs(mat[:,2])) > 5:
        raise ValueError(f"Different pose {quality:.3f}, {mat[:,2]}")
    return np.round(mat[:,2]*32)/32, quality


def registered(k, group):
    aligned = []
    placements = {}
    for n,image in group.items():
        move,quality = (np.zeros(2),1.) if k==n else locate(group[k],image)
        # In the last held poses the entire gate weaves by fractions of
        # one camera unit. Record it but keep the actors still on screen.
        placements[n] = (float(move[0]),float(move[1]),round(quality,4))
        if n in (5243,5244):
            continue  # read the details on the intact returns of those two drawings
        mat = np.eye(2,3,dtype=np.float32)
        mat[:,2] = -move
        aligned.append(cv.warpAffine(image,mat,(WIDTH,HEIGHT),
                        flags=cv.INTER_CUBIC,borderMode=cv.BORDER_REPLICATE))
    if len(aligned)>2 and k<5350:
        # No part of the travelling set can be painted on an actor. A dark
        # return of the same pose helps separate the two along the paper.
        stack = np.array(aligned,dtype=np.float32)
        med = np.median(stack,axis=0)
        low = np.quantile(stack,.18,axis=0).astype(np.float32)
        return med-.66*np.maximum(0,med-low-5),placements
    return np.median(aligned,axis=0).astype(np.float32),placements


def zones(mark):
    # A search boundary can keep a gravestone out. It never determines
    # the location or count of an actual line.
    shape = np.zeros((HEIGHT,WIDTH),np.uint8)
    for armature in mark.astype(np.int32):
        for a,b,r in [(0,1,19),(1,2,15),(1,3,19),(3,4,12),(4,5,15),
                      (2,6,16),(6,7,15),(7,8,19),(1,9,18),(9,10,13),
                      (10,11,16),(2,12,16),(12,13,14),(13,14,23)]:
            cv.line(shape,armature[a],armature[b],1,2*r)
        for p,r in zip(armature,[29,32,27]):
            cv.circle(shape,p,r,1,-1)
    return shape


# Separations from the photograph. Each entry names scenery within the
# measurement band that could otherwise be confused with a light bone.
def exclusions(k):
    return {
        5311:[(302,125,324,155),(215,137,240,166)],
        5312:[(240,144,275,200)],
        5313:[(219,148,248,171)],
        5316:[(191,127,217,142)],
        5353:[(137,145,171,165),(184,189,210,210)],
        5354:[(136,198,146,214),(150,196,193,217)],
        5355:[(133,145,166,172),(147,211,181,224)],
        5356:[(118,160,130,210),(140,180,166,196)],
        5357:[(112,191,128,213),(143,186,172,206)],
        5359:[(95,141,117,167)],
        5360:[(133,212,154,218)],
        5381:[(194,102,233,117)]
    }.get(k,[])


def levels(k):
    # The negative crosses several printing densities. In the final
    # hold the cel on the ground is substantially darker than the dancer.
    y,x = np.ogrid[:HEIGHT,:WIDTH]
    floor = np.full((HEIGHT,WIDTH),142,np.float32)
    if k<5311:
        floor[y[:,0]<114] = 122
        floor[y[:,0]>211] = 150
        if k==5171:
            floor[265:,279:] = 126
    if 5311<=k<5317:
        floor[:] = 181
        floor[y[:,0]<146] = 166
        floor[y[:,0]>290] = 154
    if 5317<=k<5350:
        floor[:] = 167
    if k>=5350:
        floor[:] = 145
        floor[y[:,0]<156] = 171
    if k>=5355:
        floor[y[:,0]>300] = 119
    if k>=5361:
        floor[y[:,0]<146] = 154
        floor[(x<237)&(y>217)] = 150
    if k==5372:
        floor[:,:255]=169
    if k>=5373:
        floor[(y>=250)&(x>=254)] = 111
        floor[309:,:254] = 128
    return floor


def domains(k,a):
    s = 3
    allowed = zones(guides(k))
    extend(k,allowed)
    floor = levels(k)
    # Resolve ink on both sides of a sliver, including slanted fingers.
    # One chalk-on-grass boundary has only one dark flank.
    low = cv.erode(a,cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
    blurred = cv.GaussianBlur(a,(5,5),.84)
    flank = np.full_like(a,255.)
    for u,v in [(2,0),(0,2),(1,1),(1,-1),(2,1),(2,-1),(1,2),(1,-2),(3,0),(0,3)]:
        one = np.roll(a,(u,v),axis=(0,1))
        two = np.roll(a,(-u,-v),axis=(0,1))
        flank = np.minimum(flank,np.maximum(one,two))
    detail = np.minimum(np.maximum(0,a-flank-20),87)
    level = np.maximum(89,floor - np.maximum(0,76-low)*.12-.41*detail)
    if k>=5373:
        level[256:,254:] = 100-.23*detail[256:,254:]
    body = a + .62*(a-blurred) - level
    # Prevent shallow bright patches leaking in near stone and grass.
    # On broad white bone the centre will exceed this level outright.
    body = np.minimum(body, np.maximum(a-150, a-low-15))
    if k>=5373:
        body[257:,254:] = a[257:,254:] + .48*(a-blurred)[257:,254:] - level[257:,254:]
    body = tune(k,a,body,detail)
    body = refine(k,a,body,detail)
    if k<5311:
        # Both ankles pass over the upper edge of the skull. The faint
        # shaft on the left shoe must not end at the leading knuckle.
        head,clasp = guides(k)[0,[0,4]].astype(int)
        y,x = np.ogrid[:360,:488]
        brush=(y<clasp[1]-13)&(x>=head[0]+18)&(x<=clasp[0]+31)
        body[brush]=a[brush]+.80*(a-blurred)[brush]-105
    body[allowed==0] = -140
    for l,t,r,b in exclusions(k):
        body[t:b,l:r] = -140
    body = clear(k,a,body,detail)
    body = recover(k,a,body)
    samples = cv.resize(body,(WIDTH*s,HEIGHT*s),interpolation=cv.INTER_CUBIC)
    active = np.uint8(samples>0)
    total,labels,stats,_ = cv.connectedComponentsWithStats(active,connectivity=8,ltype=cv.CV_16U)
    fine = cv.resize(np.uint8(a),(WIDTH*s,HEIGHT*s),interpolation=cv.INTER_CUBIC)
    edge = cv.erode(fine,cv.getStructuringElement(cv.MORPH_ELLIPSE,(13,13)))
    border = active!=cv.erode(active,np.ones((3,3),np.uint8))
    class_id = labels[border]
    def average(vals):
        return np.bincount(class_id,vals,minlength=total)/np.maximum(1,np.bincount(class_id,minlength=total))
    surround = average(edge[border])
    rim = average(fine[border].astype(float)-edge[border])
    region = labels>0
    def mean(array):
        return np.bincount(labels[region],array[region],minlength=total)/np.maximum(1,stats[:,4])
    core = mean(fine)
    strength = mean(samples)
    double = mean(cv.resize(detail,(WIDTH*s,HEIGHT*s)))
    area = stats[:,4]/9
    valid = ((strength>13)&(core-surround>69)&(area>2.3)&(rim>38)) | ((core>183)&(area>7)&(rim>34))
    valid |= (strength>10)&(area>1.5)&(double>33)&(core-surround>56)
    valid |= (core>166)&(area>22)&(rim>40)
    valid |= (core>144)&(area>2)&(double>26)&(rim>42)
    if k>=5350:
        valid |= (area>4)&(core>108)&(strength>10)&(surround<57)&(double>18)
    if k>=5373:
        valid |= (stats[:,0]>250*s)&(stats[:,1]>246*s)&(area>1.5)&(strength>8)&(rim>22)
    valid |= (core>179)&(rim>28)&(area>15)&(strength>11)
    valid |= (core>134)&(double>35)&(area>1.25)&(strength>9)
    valid |= (core>98)&(double>20)&(area>1.25)&(surround<62)&(strength>10)
    reject(k,labels,stats,valid)
    resolve(k,labels,stats,valid)
    valid[0] = False
    # A scratch beyond the pen and separate from the stroke is not
    # another phalanx. Require kinship to a substantial drawn surface.
    bone = valid[labels]
    mask = cv.dilate(np.uint8(bone),cv.getStructuringElement(cv.MORPH_ELLIPSE,(13,13)))
    _,parts,boxes,_ = cv.connectedComponentsWithStats(mask,connectivity=8,ltype=cv.CV_16U)
    bonded = boxes[:,4] >= 580
    bonded[0] = False
    selected = bone & bonded[parts]
    return selected,samples


def books(packet):
    # Separate the decoder from the contour fit. Only the owned interval
    # is spooled and a single registered family is resident at a time.
    with TemporaryDirectory(prefix="w21-scans-") as directory:
        times,groups = exposures(packet,Path(directory))
        def read(k):
            return {n:cv.imread(str(p),cv.IMREAD_GRAYSCALE) for n,p in groups[k].items()}
        # The right performer holds under the moving hand. Locate the
        # common contour on all sixteen exposures, without using the hand.
        end = [image for k in (5373,5381,5383,5385,5387) for image in read(k).values()]
        frozen = np.median(end,axis=0).astype("f")
        del end
        for k in groups:
            sample,placements = registered(k,read(k))
            if k>=5373:
                sample[256:,298:] = frozen[256:,298:]
                if k<5387:
                    sample[281:,265:] = frozen[281:,265:]
            yield k,times,(sample,placements)
