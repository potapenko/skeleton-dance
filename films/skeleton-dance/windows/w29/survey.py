"""Measure the actors in the supplied negative. No photographed set leaves this process."""
from collections import defaultdict
import csv
import hashlib
import tempfile
import subprocess
import cv2 as cv
import numpy as np

from digits import restore, toes, glance, tips as shoe_tips

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
WIDTH, HEIGHT = 488, 360
START, END = 7237, 7588
GRID = (WIDTH, HEIGHT)
D = np.uint8
F = np.float32


class Negative:
    def __init__(self, file, times):
        self.data = file
        self.first = min(times)
    def __getitem__(self, index):
        self.data.seek((index-self.first)*WIDTH*HEIGHT)
        return np.frombuffer(self.data.read(WIDTH*HEIGHT), D).reshape(HEIGHT,WIDTH)


def read_negative(packet):
    clip = packet / "original.mkv"
    with clip.open("rb") as src:
        if hashlib.file_digest(src, "sha256").hexdigest() != (
            "9eef5deb17fbc8ee3ae5df6a88131c6491ef1b1194ebea686fbf25bda568d384"
        ):
            raise RuntimeError("Check the w29 packet")
    with (packet / "timeline.csv").open() as f:
        times = {int(r["source_drawing"]): int(r["film_start"])
                 for r in csv.DictReader(f)}
    if (times[START], times[END]) != (18111, 18989):
        raise ValueError("Different time map")
    args = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
            "-filter_threads", "1", "-filter_complex_threads", "1", "-i", clip,
            "-an", "-vf", "format=gray", "-fps_mode", "passthrough",
            "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    # One anonymous local file for this window only. Read one exposure
    # at a time, even when the pressure guard has reduced the working set.
    data = tempfile.TemporaryFile()
    subprocess.run(args, timeout=45, check=True, stdout=data)
    data.seek(0)
    if hashlib.file_digest(data, "sha256").hexdigest() != (
        "d627044073db5c14c9e3a786aed5cb9c52159c00f3fb86ee67d771c3c83c65e9"
    ):
        raise ValueError("Different camera planes")
    return Negative(data, times), times


def pose(n):
    # The responses are on twos. The snap, the run in place and the
    # gallop each have a different sequence of eight camera positions.
    if n < 7255:
        return 7237
    if n < 7261:
        return n - (n - 7255) % 2
    if n < 7306:
        return 7281
    if 7309 <= n < 7342 or 7373 <= n < 7390:
        start = 7309 if n < 7342 else 7373
        i = (n - start) % 8
        return start + (i - 1 if i in (1, 5) else i)
    if n == 7425:
        return 7424
    if 7437 <= n < 7494:
        return 7437 + (n - 7437) % 8
    if 7497 <= n < 7566:
        return 7497 + (n - 7497) % 8
    if n >= 7573:
        return n - (n - 7573) % 2
    return n


def groupings():
    groups = defaultdict(list)
    for n in range(START, END + 1):
        groups[pose(n)].append(n)
    return groups


def relative(a, b, rect, pad=6):
    l, t, r, s = rect
    area = b[t-pad:s+pad, l-pad:r+pad]
    z = cv.matchTemplate(area, a[t:s, l:r], cv.TM_CCOEFF_NORMED)
    _, score, _, (x, y) = cv.minMaxLoc(z)

    def fraction(t, i):
        if 0 < i < len(t)-1:
            den = 2*(t[i-1]+t[i+1]-2*t[i])
            if abs(den) > 1e-6:
                return (t[i-1]-t[i+1])/den
        return 0.
    return (float(x-pad+fraction(z[y], x)), float(y-pad+fraction(z[:, x], y)), score)


def correct(raw):
    # Estimate paper and dense ink separately for each exposure. On two
    # returns the entire print is weak, including the paper.
    h = np.bincount(raw.ravel(), minlength=256).cumsum()
    a, b = h.searchsorted(raw.size*np.array([.003, .998]))
    return (F(raw)-float(a))/float(b-a)


def translate(a, x, y):
    return cv.warpAffine(a, F([[1, 0, x], [0, 1, y]]), GRID,
                         flags=cv.INTER_CUBIC, borderMode=cv.BORDER_REPLICATE)


def register_hold(reference, moving, delta):
    # The first scanned hold is slightly stretched between the rail and
    # the feet. Measure the displacement of each local part of that same
    # static pose before combining readings. Never align the print to the
    # negative in verification.
    xs = (45,115,180,246,303,370,443)
    ys = (113,149,190,236,282,328)
    motions = []
    for y in ys:
        row = []
        for x in xs:
            dx,dy,quality = relative(reference,moving,(x-34,y-24,x+34,y+24))
            row.append((dx,dy) if quality>.73 else delta)
        motions.append(row)
    columns = np.interp(np.arange(WIDTH), xs, np.arange(len(xs)))
    rows = np.interp(np.arange(HEIGHT), ys, np.arange(len(ys)))
    x,y = np.meshgrid(F(columns),F(rows))
    dxy = cv.remap(F(motions),x,y,cv.INTER_LINEAR,borderMode=cv.BORDER_REPLICATE)
    u,v = np.meshgrid(np.arange(WIDTH,dtype=F),np.arange(HEIGHT,dtype=F))
    return cv.remap(correct(moving),u+dxy[:,:,0],v+dxy[:,:,1],cv.INTER_CUBIC,
                    borderMode=cv.BORDER_REPLICATE)


def median_field(readings, count):
    # Median is exact at every coordinate. Page the relatively long
    # listening hold by strips instead of keeping a second stack of
    # exposures in memory during the comparison.
    if count<8:
        return np.median(np.stack(list(readings)),axis=0,overwrite_input=True)
    with tempfile.TemporaryFile() as temp:
        for v in readings:
            temp.write(v.astype('<f4',copy=False).tobytes())
        out = np.empty((HEIGHT,WIDTH),F)
        for line in range(0,HEIGHT,24):
            strip = np.empty((count,24,WIDTH),F)
            for i in range(count):
                temp.seek((i*HEIGHT+line)*WIDTH*4)
                temp.readinto(strip[i])
            out[line:line+24] = np.median(strip,axis=0,overwrite_input=True)
        return out


def upper_offset(pictures,n,anchor,x,y):
    # A second measurement at the stack registers the slight tilt
    # between the head rail and the feet. Never add the set camera.
    if (7437<=n<7494 or 7497<=n<7566) and n!=anchor:
        dx,dy,score=relative(pictures[anchor],pictures[n],(62,8,119,185))
        if score<.50:
            raise ValueError(f"Check the head recurrence at {n}")
        return round(dx-x,3),round(dy-y,3)
    return 0.,0.


def align(pictures, group, anchor):
    # Register returns of the SAME cel only. Measure offset in the
    # performance, independent of travel of the background.
    if anchor < 7437:
        rect = (9, 96, 453, 340)
    elif anchor < 7497:
        rect = (44, 20, 467, 342)
    elif anchor < 7573:
        rect = (65, 185, 436, 341)
    elif anchor < 7583:
        rect = (19, 8, 311, 166)
    else:
        rect = (54, 9, 209, 270)
    ref = pictures[anchor]
    offsets = {anchor: (0., 0.)}
    val = correct(ref)
    if len(group) > 1:
        def sample():
            yield val
            for n in group:
                if n == anchor:
                    continue
                moving=pictures[n]
                x, y, score = relative(ref, moving, rect)
                if score < .44:
                    raise ValueError(f"Check recurrence {anchor}/{n}: {score:.2f}")
                offsets[n] = (round(x, 3), round(y, 3))
                if anchor in (7237,7281):
                    yield register_hold(ref,moving,(x,y))
                else:
                    dx,dy=upper_offset(pictures,n,anchor,x,y)
                    if dx or dy:
                        u,v=np.meshgrid(np.arange(WIDTH,dtype=F),np.arange(HEIGHT,dtype=F))
                        t=np.clip((222-v)/78.,0,1)
                        t=t*t*(3.-2.*t)
                        yield cv.remap(correct(moving),u+F(x)+F(dx)*t,v+F(y)+F(dy)*t,
                                       cv.INTER_CUBIC,borderMode=cv.BORDER_REPLICATE)
                    else:
                        yield translate(correct(moving),-x,-y)
        weight = .035 if 7497 <= anchor <= 7504 else .25 if anchor in (7237,7281) else .48
        if anchor == 7587:
            # Equal weight for two readings of the same drawing, still
            # registered to 7587. The slanting bones are clearer in 7588.
            weight = 0.
        val = val*weight + median_field(sample(),len(group))*(1-weight)
    return val, offsets


def stationary(pictures):
    # Sample the grass, rail and stones where different actions leave
    # them exposed. Only used to reject static marks during measurement.
    samples = [7238, 7281, 7307, 7313, 7315, 7343, 7349, 7357, 7366, 7371,
               7377, 7385, 7393, 7399, 7403, 7407, 7415, 7425, 7431, 7439,
               7443, 7449, 7468]
    base = pictures[7315]
    def set_offset(im):
        return relative(base, im, (11, 11, 467, 89))[:2]
    def fields():
        for i in samples:
            im=pictures[i]
            x,y=set_offset(im)
            yield translate(correct(im),-x,-y)
    plate = median_field(fields(),len(samples))
    return lambda n: translate(plate, *set_offset(pictures[n]))

def box(k):
    return np.ones((k, k), D)


def footprint(n):
    # Scope each measurement to where a performer can interrupt the
    # original set. Exclude open sky, marker faces and the grave itself.
    region = np.zeros((HEIGHT, WIDTH), D)
    def rect(l,t,r,b):
        region[t:b,l:r] = 1
    if n <= 7392:
        rect(0,88 if n > 7254 else 112,488,360)
        if n < 7342:
            region[343:] = 0
        if n >= 7342:
            rect(440,90,488,360)
    elif n <= 7405:
        margin = (8, 9, 11, 18, 30, 58, 76, 95, 113, 122, 143, 155, 168)[n-7393]
        rect(margin,80,483-margin,352)
    elif n < 7412:
        margin = [166,163,153,136,114,96][n-7406]
        rect(margin,22,468-margin,332)
    elif n < 7437:
        rect(53,0 if n>=7430 else 20,451,355)
        if n in range(7421,7427):
            region[:(216 if n==7424 else 127)] = 0
    elif n < 7566:
        rect(41,1,139,233)
        rect(36,168,482,352)
        if n < 7494:
            region[:22] = 0
    else:
        raise ValueError("Use the flying group bounds after the last stride")
    return region


def gauss(a, sigma):
    return cv.GaussianBlur(a, (0,0), sigma)


def islands(field, core, min_area):
    count, labels, stats, _ = cv.connectedComponentsWithStats(D(field))
    peaks = np.bincount(labels[core].ravel(), minlength=count)
    passed = (stats[:,4] >= min_area) & (peaks > 0)
    passed[0] = False
    return D(passed[labels])


def leap(n):
    # Outside limits of the flying group. Especially important for
    # the thin rear toes which reach well below the bent front legs.
    bands = {
        7566: [(42,33),(93,30),(135,163),(247,169),(308,196),(430,181),(438,253),
               (390,341),(112,341),(109,219),(44,158)],
        7567: [(38,25),(91,22),(127,163),(248,159),(311,187),(438,195),(413,335),
               (109,335),(106,192),(78,177)],
        7568: [(18,16),(66,15),(136,146),(225,132),(361,181),(437,205),
               (424,338),(106,337),(103,172),(49,124)],
        7569: [(5,11),(55,10),(129,133),(232,119),(362,163),(435,211),
               (447,344),(155,336),(88,225),(99,158),(57,119)],
        7570: [(0,12),(53,12),(111,72),(245,102),(346,151),(432,209),(466,344),
               (315,343),(228,290),(102,243),(103,142),(66,110),(0,75)],
        7571: [(0,40),(164,62),(416,160),(486,348),(266,336),(224,215),
               (135,214),(109,146),(109,117),(63,107),(0,91)],
        7572: [(0,51),(154,48),(277,62),(450,182),(488,343),(359,349),(254,259),
               (250,164),(149,175),(132,111),(66,106),(0,125)],
        7573: [(0,91),(101,46),(234,35),(435,187),(488,259),(488,350),(411,348),
               (331,261),(251,150),(150,137),(135,96),(63,116),(43,141),(0,152)],
        7575: [(0,108),(114,27),(249,14),(417,123),(488,217),(488,310),(452,313),
               (391,179),(353,214),(243,167),(178,129),(136,116),(103,85),(44,171),(0,174)],
        7577: [(0,161),(64,36),(114,6),(311,12),(415,96),(488,183),(488,257),(437,256),
               (360,126),(294,168),(235,130),(220,99),(110,105),(104,80),(52,185),(48,211),(0,210)],
        7579: [(0,202),(71,38),(162,0),(352,0),(474,128),(478,205),(419,205),
               (355,93),(279,110),(232,115),(222,75),(182,81),(114,115),
               (98,104),(50,243),(0,242)],
        7581: [(15,272),(20,161),(80,67),(173,0),(358,0),(464,97),(463,164),
               (414,145),(365,60),(305,107),(210,96),(163,88),(148,135),(94,152),(75,271)],
        7583: [(35,306),(33,158),(106,0),(318,0),(441,68),(450,114),(404,112),(366,66),
               (299,49),(188,98),(158,72),(129,168),(96,170),(83,304)],
        7585: [(44,328),(42,180),(114,0),(375,0),(425,63),(387,68),(292,42),(202,87),
               (169,61),(124,189),(98,209),(89,300),(92,328)],
        7587: [(54,328),(57,177),(110,32),(170,0),(346,0),(377,36),(330,35),(257,22),
               (243,63),(218,57),(210,112),(161,94),(149,168),(116,223),(104,237),(98,328)]
    }
    out = np.zeros((HEIGHT,WIDTH),D)
    cv.fillPoly(out,[np.int32(bands[n])],1)
    out = cv.dilate(out,box(7))
    # The pale lip and distant fence run through several clearances.
    # The gap between the extended toes and the crown opens wider as
    # the assembly rolls over. Do not assign the rail to an actor.
    if n==7566:
        out[146:179,:67]=0
        out[84:178,137:189]=0
    if n==7568:
        out[134:154,:66]=0
    if n==7571:
        out[:68,94:127]=0
    if n==7572:
        out[157:204,124:154]=0
    if n==7573:
        out[76:173,:12]=0
        out[111:143,129:163]=0
    if n==7575:
        out[113:126,:24]=0
        out[166:,:60]=0
        out[116:149,147:265]=0
    if n==7577:
        out[103:136,93:225]=0
    if n==7579:
        out[108:139,158:359]=0
        out[96:117,201:236]=0
    if n==7581:
        out[92:,175:398]=0
        out[120:192,:31]=0
    if n==7583:
        out[117:143,:55]=0
    if n==7585:
        out[194:253,98:]=0
    if n==7587:
        out[120:148,153:]=0
        out[221:246,:66]=0
    return out


def signals(im, bg, n):
    mask = leap(n) if n >= 7566 else footprint(n)
    detail = im-gauss(im,.9)

    v = cv.dilate(im,box(7))
    dark = np.ones_like(im)
    for i, j in ((0,1),(1,0),(1,1),(1,-1)):
        a = np.minimum.reduce([np.roll(im,(i*s,j*s),axis=(0,1)) for s in (1,2,3,4)])
        b = np.minimum.reduce([np.roll(im,(-i*s,-j*s),axis=(0,1)) for s in (1,2,3,4)])
        dark = np.minimum(dark, np.maximum(a,b))
    bar = im-dark

    # The broadest bone interiors are close to paper white. Dark
    # surround lowers the optimum level along thin inked curves.
    level = np.clip(.473 + .53*dark + .22*(v-.88),.405,.738)
    field = im + .51*detail - level
    # Against the dark trunk a fine light ridge can have very little
    # energy. The core still lies between independently read pen marks.
    field += .039*((im<.78)&(dark<.27))
    yy,xx=np.ogrid[:HEIGHT,:WIDTH]
    if bg is not None:
        high = cv.dilate(bg,box(5))
        low = cv.erode(bg,box(5))
        diff = np.maximum(im-high,low-im)
        change = cv.dilate(diff,box(7))
        seed = ((im>.826)&(im-bg>.105))|((bar>.385)&(im>.56)&(change>.263))
        protected = ((high>.701)&(yy<=193))
        # The dark outline has to be present on a light background even
        # where the bone crosses a bright ridge or a fence reflection.
        outside = (change<.183)&(protected | (diff<.055))
        seed &= ~outside
        if n>=7436:
            mask[0:185,132:]=0
    else:
        seed = ((im>.84)&(v>.886))|((bar>.43)&(im>.675))
        outside = np.zeros(im.shape,bool)
        change = np.ones_like(im)
    # Preserve the whole contour across the glint behind a performer.
    wide = cv.morphologyEx(D((im>.785)&(mask>0)),cv.MORPH_OPEN,box(7))
    access = (mask>0)&(~outside | (wide>0))
    bright = islands((field>0)&access,seed,5)
    reach = cv.dilate(bright,box(7))
    # Admit narrow, faint fingers and long toe tips only as crests
    # between the two ink outlines. Scan from each extremity, keeping
    # dark separators even where several toes lie against each other.
    foot = (yy>245)
    hand = (yy>154)&(yy<264)
    if n<=7341:
        foot = (((yy>=321)&(yy<=337))|((yy>=273)&(yy<=290)&(xx>124)&(xx<343)))
        hand = ((yy>158)&(yy<258)&((xx<68)|((xx>99)&(xx<166))|
                ((xx>192)&(xx<277))|((xx>306)&(xx<369))|(xx>402)))
        if n in (7259,7281,7306):
            hand |= (yy>94)&(yy<161)
    if 7404<=n<7432:
        hand = yy>56
        foot = yy>209
    if n>=7432:
        hand = yy<0
        if n>=7566: foot = yy>0
    thin = (foot|hand)&(mask>0)
    local = cv.dilate(D(dark<.25),box(7))
    peak = (im>.29)&(bar>.134)&(dark<.37)&(detail>.025)
    weak = (im>.19)&(bar>.079)&(dark<.209)&(detail>.024)
    branch = (thin & (peak|weak) & (local>0))
    if bg is not None:
        branch &= ((change>.14)|((bg<.295)&(bar>.105)))
    start = (reach>0)|((bar>.195)&(im>.35)&(dark<.25))
    ridges = islands(branch, start, 7)
    ridges = islands(ridges,(cv.dilate(bright,box(25))>0),5)
    if n>=7432:
        # The last exposure of the long gallop has very faint toe tips.
        # Recover a true crest between two dark strokes. Stop at the end
        # of that crest even when a paler grass mark runs on behind it.
        ground = (yy>241) if n<7566 else (yy>150)
        swept=(im>.295)&(bar>.122)&(dark<.405)&(detail>.019)&(mask>0)&ground
        ridge=islands(swept,(bar>.175)&(dark<.32),6)
        ridges |= islands(ridge,cv.dilate(bright,box(19))>0,5)
    # The profiles change from two sockets to one before the step.
    # Recover the narrow teeth and the return of the lower jaw while
    # excluding the glint on the rail passing behind the open mouth.
    if 7436<=n<7566:
        front=(xx>53)&(xx<124)&(yy<218)
        rim=(im>.284)&(bar>.169)&(dark<.234)&(detail>.021)&front
        if bg is not None:
            rim &= (change>.15)
        ridges |= islands(rim,cv.dilate(bright,box(5))>0,3)
    support = D((bright>0)|(ridges>0))
    ivory = np.where(cv.dilate(support,box(3))>0,field,-.325)
    ivory = np.where((support==0)&(field>0),-.14,ivory)
    ivory = np.where(ridges>0,np.maximum(ivory,np.clip(bar-.075,.065,.177)),ivory)
    # Isolate the deep pen field inside an orbit or the rib basket.
    # The contour itself receives its outside stroke in Cairo.
    distance = cv.distanceTransform(1-support, cv.DIST_L2, 5)
    enclosing = cv.morphologyEx(support, cv.MORPH_CLOSE,
                                cv.getStructuringElement(cv.MORPH_ELLIPSE,(18,18)),
                                borderType=cv.BORDER_CONSTANT,borderValue=0)
    black = np.minimum(.255-(im+.29*detail),np.where(enclosing,.26,(1.15-distance)*.46))
    if bg is not None:
        black = np.minimum(black, np.maximum((bg-im)-.019, (2.4-distance)*.15))
    if n==7587:
        # At the camera stop, separate pale cut ends and the thin
        # divisions of folded limbs from the rail just behind them.
        # Estimate the enamel edge from the two exposures and retain
        # the directed ridges inside the extended tips.
        pale = im+.44*detail-.576
        tips = ((yy<58)&(xx>218))|((yy>=120)&(yy<232)&(xx>103)&(xx<150))
        tops = (yy<231)&(mask>0)
        eligible = islands((pale>0)&tops,(im>.685)&(support>0),3)
        scan = np.where(cv.dilate(eligible,box(3))>0,pale,-.29)
        scan[(eligible==0)&(scan>0)]=-.18
        scan = np.where(tips&(support>0)&(im>.395),np.maximum(scan,ivory),scan)
        ivory[tops] = scan[tops]
        distance = cv.distanceTransform(D(ivory<=0),cv.DIST_L2,5)
        black[tops&(distance>6.5)] = -.2
    # The backs of the skulls cross the cover. Neither its bevel nor
    # the light on the rim belongs to the assembly of bones.
    if n>=7583:
        edges = {7583:(39,85,305),7585:(46,92,327),7587:(57,98,327)}
        l,r,b=edges[n]
        take=((yy>=278)&((xx<l)|(xx>r))) | (yy>=b)
        ivory[take]=black[take]=-.31
    # A stroke crossing one of the narrow gaps between skulls belongs
    # to a rail unless the paper continues into a face.
    if 7436<=n<=7565:
        crown = D(ivory>0)
        core = cv.dilate(cv.erode(crown,box(11)),box(11))
        side = cv.dilate(core,cv.getStructuringElement(cv.MORPH_ELLIPSE,(17,43)))
        swept = (yy<185)&(side==0)
        ivory[swept]=black[swept]=-.28
    # Confirm doubtful isolated spots against their neighbours. Keep
    # the brief flying fragment interval outside this stationary test.
    if n<7406 or 7435<=n<7497:
        count,lab,stats,_ = cv.connectedComponentsWithStats(D(ivory>0))
        enough = (stats[:,4]>15)
        level_change = np.bincount(lab[(diff>.105)&(im>.42)],minlength=count)
        signed_core = np.bincount(lab[im>.71],minlength=count)
        valid = (enough | (level_change>2) | ((signed_core>2)&(level_change>0)))
        # At the very edge preserve the dim outer hand and leg.
        valid |= (stats[:,0]<19) | (stats[:,0]>449) | (stats[:,1]>271)
        valid[0] = True
        ivory[~valid[lab]] = -.25
    if n>=7566:
        count,lab,stats,_ = cv.connectedComponentsWithStats(D(ivory>0))
        tiny=stats[:,4]<14
        wide=D((tiny[lab]==0)&(lab>0))
        distance=cv.distanceTransform(1-wide,cv.DIST_L2,5)
        ivory[(distance>5.)&tiny[lab]]=-.25
    if n<7406 or n>=7434:
        # A pale scratch in the top of a held skull is never a new eye.
        darkdist=cv.distanceTransform(D(ivory<=0),cv.DIST_L2,5)
        black[darkdist>10]=-.24
    patches = {
        7237:[(112,136,119,160),(315,145,335,154),(317,154,333,156),(132,150,141,186),
              (332,154,338,177),(55,226,64,244)],
        7281:[(77,109,90,116),(114,180,121,191),(95,108,110,133),(133,153,147,190),
              (266,122,272,132),(405,105,410,115),(154,144,164,160),
              (193,184,204,214),(334,152,341,166),(161,284,183,290)],
        7313:[(42,137,62,144),(354,151,368,164),(14,135,31,145)],
        7373:[(137,145,148,164)],
        7407:[(288,157,306,201),(227,81,248,94)],
        7432:[(82,104,109,118),(118,116,135,123)],
        7566:[(38,140,71,175),(143,148,157,175)],
        7571:[(103,55,115,72)],
        7573:[(0,106,13,151)],
        7581:[(10,110,47,147),(10,145,29,180),(220,93,320,130)],
        7583:[(15,73,53,145)],
        7587:[(146,153,164,181),(97,49,108,65),(76,106,88,123),
              (137,176,153,187),(57,227,70,238),(53,296,64,305),(64,267,72,277),(90,271,102,279),(63,106,81,122)]
    }
    # Registered glints that touch one silhouette and separate on the
    # next pose. Compare the top of each near crown against clear paper
    # before excluding the rail. The bright cap of the upright at
    # x=134 shows above, then alongside the distant shoulder.
    glints = {
        7257:[(65,114,91,129),(130,125,149,144)],
        7259:[(60,113,76,124)],
        7306:[(83,106,107,119)],
        7307:[(83,114,109,128),(116,136,124,150),(134,117,146,137)],
        7308:[(103,111,136,133)],
        7309:[(97,120,132,144),(286,135,301,144)],
        7311:[(117,126,129,147)],
        7312:[(14,138,37,147),(133,130,149,138)],
        7313:[(12,131,25,150),(131,116,140,145),(138,116,145,132)],
        7316:[(85,111,107,128),(114,130,129,147),(131,125,145,153)],
        7342:[(70,120,83,138),(116,132,123,141)],
        7343:[(131,125,146,145)],
        7344:[(62,111,90,130)],
        7346:[(63,109,84,125),(87,126,96,143)],
        7348:[(68,118,80,136)],
        7349:[(42,121,68,145),(133,121,147,144)],
        7350:[(130,114,147,130),(64,114,71,131)],
        7351:[(0,109,39,144),(3,143,23,151),(62,107,83,127),(128,119,145,127)],
        7353:[(122,115,147,128)],
        7355:[(31,136,43,145)],
        7359:[(65,111,82,123)],
        7360:[(13,113,22,147)],
        7361:[(133,121,151,142)],
        7362:[(0,111,29,140)],
        7363:[(42,112,71,135)],
        7367:[(40,115,60,130)],
        7368:[(5,120,29,145)],
        7369:[(134,123,148,137)],
        7370:[(10,114,34,142)],
        7371:[(0,109,18,137),(14,130,30,145)],
        7372:[(76,104,111,118)],
        7373:[(80,108,113,128)],
        7375:[(0,110,18,137),(89,94,106,113)],
        7376:[(62,104,86,128)],
        7380:[(0,110,18,135)],
        7390:[(0,111,37,138),(79,92,105,110)],
        7395:[(84,104,103,111)],
        7397:[(132,126,148,142)],
        7400:[(124,107,146,149)],
        7430:[(128,123,144,146)],
        7433:[(79,127,105,141),(110,133,128,144)],
        7434:[(78,126,102,140),(111,132,126,147)],
        7435:[(78,126,104,139),(112,137,127,147)]
    }
    for x,y,r,b in (*patches.get(n,()), *glints.get(n,())):
        ivory[y:b,x:r]=black[y:b,x:r]=-.27
    # The same tiny glint of grass remains between the two outward
    # groups while the legs leave the bottom of the camera.
    if 7367<=n<7390:
        ivory[247:273,222:266]=black[247:273,222:266]=-.31
    # The persistent grey speck on the fourth dome is painted at its
    # own density in C++. The uninterrupted enamel lies underneath.
    if n==7237:
        dust=(xx>=383)&(xx<390)&(yy>141)&(yy<148)
        ivory[dust]=.31
        black[dust]=-.23
    if 7437<=n<=7504:
        from landmarks import crowns
        from jaws import recover
        recover(im,ivory,black,crowns(n,ivory))
    if n==7281:
        # The thin temple between the two listening sockets is paler
        # than the edge against the rail. Read that local pen-to-paper
        # midpoint separately so neither upper arc takes a bite out of it.
        temple=np.s_[109:129,171:201]
        mid=im[temple]+.18*detail[temple]-.458
        ivory[temple]=np.maximum(ivory[temple],mid)
    restore(ivory,black,n,im)
    glance(ivory,black,n,im)
    toes(ivory,black,n,im)
    shoe_tips(ivory,im,n)
    return F(np.clip(ivory,-.34,.42)),F(np.clip(black,-.255,.24))

def diagnostic(ivory,black):
    paper = np.full(ivory.shape,112,D)
    paper[black>0] = 16
    paper[cv.dilate(D(ivory>0),box(3))>0] = 10
    paper[ivory>0] = 230
    return paper
