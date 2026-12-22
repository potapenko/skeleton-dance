"""Measure the exposed ink boundaries, including faint interior divisions."""

import cv2 as cv
import numpy as np

Y, X = np.indices((360, 488), dtype=np.float32)


def flank_contrast(a):
    """Test both sides of a small stroke, including diagonal fingers."""
    pad = cv.copyMakeBorder(a, 5, 5, 5, 5, cv.BORDER_REPLICATE)
    def sample(dy, dx):
        return pad[5+dy:365+dy, 5+dx:493+dx]

    result = np.zeros_like(a)
    for dx, dy in ((1, 0), (0, 1), (1, 1), (1, -1)):
        left = np.minimum.reduce([sample(dx*i, dy*i) for i in range(1, 5)])
        right = np.minimum.reduce([sample(-dx*i, -dy*i) for i in range(1, 5)])
        result = np.maximum(result, a - np.maximum(left, right))
    return result


def tube(m, a, b, radius, label=1):
    cv.line(m, tuple(np.rint(a).astype(int)), tuple(np.rint(b).astype(int)), label, round(2*radius))


def instrument(mark, d):
    head, chest, shoulder, elbow, grip, end, far, hand, striker = mark
    # Regions of interest include both edges of the object. Only the
    # local contrast measurement determines the actual boundaries.
    m = np.zeros((360, 488), np.uint8)
    tube(m, head, head + (0, 38), 37)
    tube(m, chest+(-4, -19), chest+(-3, 9), 38)
    tube(m, chest, (165, 217), 21)
    for a, b in ((shoulder, elbow), (elbow, grip), (head+(6, 26), far), (far, hand)):
        tube(m, a, b, 23)
    for h, z in ((grip, end), (hand, striker)):
        tube(m, h, h, 34 if d < 5418 else 36)
        if z[0]:
            tube(m, h, z, 14)
    m[181:311, 81:227] = 1
    m[283:317, 73:231] = 1
    if d <= 5401:
        m[198:317, 95:239] = 1
        m[294:316, 123:244] = 1
    return m


def support(d, p):
    m = np.zeros((360, 488), np.uint8)
    if d >= 5425:
        m[197:291, 402:469] = 1
        m[234:299, 312:423] = 1
        m[237:280, 207:338] = 1
        m[260:341, 225:325] = 1
        m[260:341, 359:488] = 1
        return m
    head, hip, front, rear, k1, k2, a, b = p
    tube(m, head, head+(12, 38), 35)
    tube(m, hip, hip+(-18, 0), 33)
    tube(m, hip, rear, 21)
    tube(m, front, rear, 40)
    tube(m, front, head, 17)
    for u, z in ((hip, k1), (hip, k2), (k1, (241, 311)), (k2, (264, 327))):
        tube(m, u, z, 18)
    m[264:342, 307:451] = 1
    m[295:342, 221:337] = 1
    if d >= 5421:
        m[280:341, 361:] = 1
    return m


def plate_levels(a, d, p, player):
    x, y = p[0].round().astype(int)
    white = np.percentile(a[y-16:y+8, x-18:x+18], 93)
    # Falloff across the print and the thinner, darker phalanges
    # require their own measurements, independent of the upper skull.
    valley = np.percentile(a, 1)
    base = .49*white + .51*valley + 8
    if player:
        return (base - 13*np.clip((Y-162)/116, 0, 1) -
                17*np.clip((Y-288)/14, 0, 1))
    return (base - 12*np.clip((Y-234)/49, 0, 1) -
            14*np.clip((Y-298)/14, 0, 1))


def visible(a, d, mark, player):
    v = a.astype(np.float32)
    guide = instrument(mark, d) if player else support(d, mark)
    levels = plate_levels(a, d, mark, player)
    high = np.percentile(v[max(0,int(mark[0,1])-17):int(mark[0,1])+10,
                            int(mark[0,0])-17:int(mark[0,0])+18],93)
    if not player:
        levels += 2.
    # The same surface against the pale stone or the darker tree has
    # a dark dividing line. Look for an enclosed island of enamel.
    ink = cv.erode(v, np.ones((5, 5), np.uint8))
    threshold = v - levels
    if player:
        # Some faint borders in the print share a sample with light grass.
        # Protect the dark minimum in either direction before following it.
        ground = (Y > 162) & (Y < 300) & (X < 228)
        threshold[ground] -= 9
    n, labels, stats, centroids = cv.connectedComponentsWithStats(np.uint8(threshold > 0), connectivity=4)
    size = stats[:, 4]
    u, z = centroids.T
    def portion(test):
        return np.bincount(labels[test], minlength=n) / size
    within = portion(guide != 0)
    border = portion(ink < .31*high)
    core = portion(v > high*.77)
    thin = portion((v-ink>62) & (ink < .32*high))
    accept = ((within > .65) & (size >= 2) & (size < 6700)
              & ((core > .125) | (thin > .76) | ((z > 290) & (border > .78))))
    accept[0] = False
    if player:
        # Outside a grip the headstone, small rock, twig and tail continue
        # unbroken through the shot. Exclude their reflected edges.
        accept &= ~((u > 78) & (u < 117) & (z > 174) & (z < 199) &
                    ((d < 5421) | (d > 5423) | ((d == 5423) & (u>99))))
        accept &= ~((u > 208) & (z > 240) & (u < 227) & (z < 271) & (size < 100))
        accept &= ~((u > 223) & (z > 275) & (stats[:,0] > 219))
        accept &= ~((u >= 376) & (z >= 235) & (size > 700))
        if d >= 5425:
            accept &= ~((z > 248) & (u > 225) & (size < 130))
            accept &= ~((u > 266) & (z < 142) & (core < .13) & (size > 22) & (border < .64))
        else:
            accept &= ~((u > 234) & (z > 245) & (size > 215))
    if player:
        # Where the outside luminance touches the enamel through a
        # worn outline, follow the crest between the two valleys.
        skull, _, shoulder, elbow, grip, tip, far, hand, striker = mark
        for end in (tip,striker):
            if end[0] > 0:
                close = (u-end[0])**2 + (z-end[1])**2 < 12**2
                accept |= (close & (size > 6) & (size < 110) & (border > .65))
        # A dark return below the curled fingers is part of the grip,
        # including on the foreshortened side.
        for center in (grip,hand):
            close = (u-center[0])**2 + (z-center[1])**2 < 34**2
            accept |= (close & (size > 5) & (size < 1200) & (border > .71)
                       & (thin > .28) & (core > .015))
        if 5425 <= d:
            accept &= ~((u>218) & (z>241) & (size<145) & (u<398))
        # The raised lip just behind each striker must stay on the set.
        accept &= ~(((u<49)&(z>104)&(z<125)&(size<245)) |
                    ((u>262)&(u<345)&(z>46)&(z<76)&(stats[:,3]<22)&
                     (border<.72)&(core<.96)))
        accept &= ~((u>222)&(u<249)&(z>29)&(z<111)&(stats[:,2]<11)&
                    (size<135) & (border<.86))
        accept &= ~((size < 7) & (core<.1) & (z<100))
        # Keep the left and right groups of low toes separately.
        accept &= ~((size>2900) & (z>220) & (border<.47))
    selected = accept[labels]
    if player:
        for lift in (14, 26, 40):
            possible = np.uint8(threshold > lift)
            n, labels, stats, centroids = cv.connectedComponentsWithStats(possible,connectivity=4)
            size = stats[:,4]
            u, z = centroids.T
            lost = (portion(guide>0)>.66) & (portion(selected)<.15) & (size>28) & (size<4100)
            lost &= (portion(v>high*.81)>.37) & (portion(ink < .37*high)>.41)
            lost &= ~((u>205)&(z>231)) & ~((u>268)&(u<344)&(z<76)&(stats[:,3]<27))
            lost &= ~((u<110)&(z>175)&(z<201))
            lost[0]=False
            selected |= lost[labels]
        # Worn ink can put the pale cap in the same range as a finger.
        # Use known return positions on the set to disambiguate those islands.
        n, labels, stats, centroids = cv.connectedComponentsWithStats(np.uint8(selected))
        size=stats[:,4]
        u,z=centroids.T
        x,y,w,h,_=stats.T
        reject=((x>=225)&(x<=242)&(y<=85)&(w<16)&(size<205)&(d!=5472))
        reject |= ((x>=225)&(x<=234)&(y<=95)&(y>=80)&(w<6)&(size<48))
        reject |= ((x>=263)&(x<=312)&(y>=47)&(y<=56)&(w>44)&(h<44)&(size>590))
        reject |= (size<=5)&(z<96)
        if d>=5425:
            reject |= (x>226)&(y>235)&(h<10)
            reject |= (x>220)&(z>255)
        if d==5551:
            pelvis=(Y>=180)&(Y<=214)&(X>118)&(X<201)
            n2,seg,props,_=cv.connectedComponentsWithStats(np.uint8(pelvis&(threshold>22)))
            selected |= (props[seg,4]>350)&(seg!=0)&(v>188)
        if d==5578:
            end=(X>=355)&(X<392)&(Y>135)&(Y<169)
            selected |= end&(threshold>12)
        reject |= ((x>=22)&(x<=37)&(y>=104)&(y<=110)&(h<=17)&(w<=28))
        reject |= ((x>=231)&(x<=243)&(y>=65)&(y<=81)&(w<=14)&(h<32))
        if d>=5425:
            reject |= (x>221)&(z>=255)&(w>28)&(h<16)
        selected &= ~reject[labels]
        if d==5508:
            # The illuminated wedge above the fist was connected to the
            # skull of the stick in the transfer. Recover only the hand.
            palm = ((X-287)/16)**2 + ((Y-75)/15)**2 < 1.
            selected |= (palm & (v>151) & (X<302) & (Y>61))
        if d==5578:
            end=(X>=356)&(X<409)&(Y>128)&(Y<167)
            selected |= end&(v>132)
        if d==5551:
            # Separate the fork of the pelvis from the pale ground on
            # the right. The boundary crosses before the right hip ball.
            selected[(X>190)&(X<204)&(Y>167)&(Y<210)]=False
    # A single light fleck beside an arm is usually the other side of
    # the pen line. Reject the reflected island, retaining thin toe tips.
    n, labels, stats, centroids=cv.connectedComponentsWithStats(np.uint8(selected))
    size=stats[:,4]
    u,z=centroids.T
    x,y,w,h,_=stats.T
    bright=portion(v>.74*high)
    local=portion(flank_contrast(v)>43)
    remove=(size<=8) | ((size<42)&(bright<.06)&(local<.44))
    if not player:
        remove &= ~((z>231)&(z<271)&(size>=5)&(local>.45))
    remove &= ~((z>294)&(size>=10)&(local>.31))
    selected &= ~remove[labels]
    # Recover both sides of the thin enamel on either side of a seam.
    # Do not expand across a valley. Shadows on the supporting actor
    # have lower contrast than the photographed player's hands.
    hx,hy=mark[0]
    face=((X-hx)/34)**2 + ((Y-hy-17)/42)**2 < 1
    grow = np.where(face,16.,8.) if player else np.where(face,12.,7.)
    neighbour=cv.dilate(selected.astype(np.uint8),np.ones((3,3),np.uint8))>0
    threshold=threshold+grow
    selected |= (threshold>0)&neighbour
    # Fine ink under the arm and across the bridge between nose and
    # eye can be lighter than the socket itself. Use the local maximum
    # on the pale strip only where it is bounded by two dark valleys.
    fine = face & (Y>hy+3) & (Y<hy+52)
    ridge = flank_contrast(v)
    # The two narrow nasal margins can be dimmer than half the
    # surrounding enamel. At a diagonal the brightest part can even
    # lie more than one camera unit from a larger white region.
    bridge = (ridge > 43)&(v>60)&fine
    selected |= bridge & neighbour
    threshold[bridge] = np.maximum(threshold[bridge],ridge[bridge]-39)
    if player:
        window = (Y>=hy+2)&(Y<=hy+27)&(X>=hx-13)&(X<=hx+26)
        # Recover a narrow, persistent bright return bounded on both
        # sides by the photographed dark apertures. Outside the face
        # the same tones can belong to stone or to a stick in motion.
        nearby=cv.morphologyEx(selected.astype(np.uint8), cv.MORPH_CLOSE,
                              cv.getStructuringElement(cv.MORPH_ELLIPSE,(17,17)))
        narrow = window & (nearby>0) & (ridge>=28.) & (v>=54.)
        # Retain only paths that lead to already measured enamel.
        islands,ids,stats,_=cv.connectedComponentsWithStats(np.uint8(narrow))
        attached=np.bincount(ids[neighbour],minlength=islands)>0
        attached[0]=False
        extra=narrow & attached[ids]
        selected |= extra
        threshold[extra]=np.maximum(threshold[extra],np.maximum(23.,ridge[extra]-20))
    if player and d==5389:
        # The furthest lifted fingertip is a faint stroke against the
        # sloping arm of the tree. Its base sits on the bent knuckle.
        # Distinguish the first digit from the patch of light
        # under its knuckle. The ray goes down and left from the bend.
        band = (X>=230)&(X<=245)&(Y>=189)&(Y<=205)
        axis = (X+.82*(Y-189)-243.)
        selected |= band&(np.abs(axis)<1.65)&(v>79)
        selected &= ~(band&(Y>196)&(axis>3)&(X<245))
        threshold[band&(np.abs(axis)<1.65)]=v[band&(np.abs(axis)<1.65)]-79
    if player:
        # Rejected light fragments directly outside the curve of
        # the right leg on the deep squat have no visible ink flank.
        n, labels, stats, centers = cv.connectedComponentsWithStats(np.uint8(selected))
        u,z=centers.T
        size=stats[:,4]
        little = ((size<137)&(z>274)&(z<299)&(u>175)&(u<218))
        little |= ((size<98)&(z>190)&(z<209)&(u>162)&(u<183)&(d in (5497,5498)))
        little |= ((u>342)&(u<362)&(z>54)&(z<98)&(size<100)&(d==5545))
        selected &= ~little[labels]
    else:
        # Match the thin intercostal line to its local dark flanks,
        # away from the arm and the lower horizontal border.
        cage = (X>327)&(X<385)&(Y>233)&(Y<279)
        selected |= cage & (ridge>50)&(v>76)&neighbour
    return threshold, selected
