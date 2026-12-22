"""Measure closed curve knots from the private w30 packet, never a playback image."""
from pathlib import Path
import argparse
import hashlib
import struct
import zlib

from survey import DIVE, DUST, LIFT, SHAFT, TURN, cv, np, original


def paths(image, x, y, level, peak, min_area=.85, tolerance=.23, scale=4):
    # Locate a sub-pixel break between ivory and the pen. Discard isolated
    # dark-film speckle, but keep hollows and the narrow gap within a split.
    hi = cv.resize(image, None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    bits = np.uint8(hi > level)
    # Test the actual component. In particular, the moving wrist can sit
    # inside a much larger field of grass with a lower local peak.
    count, labels = cv.connectedComponents(bits, connectivity=8)
    valid = np.zeros(count, np.uint8)
    # Only original samples count as peak evidence. Cubic overshoot
    # at a search boundary cannot turn an adjacent patch into a finger.
    centres = labels[scale//2::scale,scale//2::scale]
    valid[np.unique(centres[image >= peak])] = 1
    valid[0] = 0
    contours, hierarchy = cv.findContours(valid[labels], cv.RETR_CCOMP, cv.CHAIN_APPROX_SIMPLE)
    if hierarchy is None:
        return []
    result = []
    for k, ring in enumerate(contours):
        if hierarchy[0,k,3] >= 0 or cv.contourArea(ring) < min_area * scale * scale:
            continue
        while k >= 0:
            contour = contours[k]
            if cv.contourArea(contour) >= .45 * scale * scale:
                vertices = cv.approxPolyDP(contour, tolerance * scale, True).reshape(-1,2)
                if len(vertices) >= 3:
                    result.append((vertices * (32//scale) + (16//scale) + [x*32, y*32]).astype("<u2"))
            k = hierarchy[0,k,2] if hierarchy[0,k,3] < 0 else hierarchy[0,k,0]
    return result


def fenced(a, rows):
    out = np.zeros_like(a)
    heights, left, right = np.array(rows).T
    ys = np.arange(heights[0], heights[-1]+1)
    for y, l, r in zip(ys, np.interp(ys, heights, left), np.interp(ys, heights, right)):
        out[y, int(l):int(r)] = a[y, int(l):int(r)]
    return out


def collection(a, box, level=149, peak=179, smallest=.8, tolerance=.23, scale=4):
    x,y,r,b=box
    return paths(a[y:b,x:r],x,y,level,peak,smallest,tolerance,scale)


def profiles(d,a):
    # The dark ground is almost as bright as some of the back teeth.
    # Search each profile independently of the rail and slab. The chin
    # in the lower opening continues behind the near edge, never above it.
    box = {7588:(55,220,105,328),7589:(66,252,116,328),
           7591:(78,299,126,328)}[d]
    body = np.zeros_like(a)
    x,y,r,b = box
    body[y:b,x:r] = a[y:b,x:r]
    if d==7588:
        body[278:292,102:]=0
        body[299:302,:63]=0
        body[302:310,:69]=0
        body[298:313,97:]=0
        body[221:238,65:72]=0
    if d==7589:
        body[280:293,114:]=0
        body[296:310,:71]=0
        body[298:312,111:]=0
        body[:275,:80]=0
    if d==7591:
        body[:308,:90]=0
        body[:310,117:]=0
    rings = collection(body,box,151,193,1.15,.34)
    return [ring for ring in rings if cv.contourArea(ring.astype(np.int32))>=1024*3]


def dive(d, a):
    region = fenced(a, SHAFT[d])
    # Exclude reflections on the set. The top of the slab intersects
    # the bent limbs twice before it covers the tips.
    if d == 7588:
        region[224:237,123:] = 0
    if d == 7589:
        region[146:200,149:] = 0
    if d == 7599:
        region[232:250, :116] = 0
    if d == 7591:
        region[280:292,:90] = 0
    if d == 7603:
        region[178:196,:132] = 0
    # Small, isolated highlights on the rail have no enclosing ink edge.
    # Restrict measurements to local ivory surrounded by its darker ink.
    # The rail peeks through the openings and the grass can be brighter
    # than small toes. The skull interiors are near-uniform and much wider.
    kernel = np.ones((9,9),np.uint8)
    seed = 192 if d in (7597,7603,7609) else 204
    outside = (cv.dilate(a,kernel)<seed) | ((cv.erode(a,kernel)>102)&(a<192))
    region[outside] = 0
    if d == 7588:
        region[110:145, :79] = 0
        region[285:310,:57] = 0
        region[278:291,102:] = 0
    if d == 7589:
        region[101:145,:83] = 0
    if d == 7591:
        region[295:310,120:133] = 0
        region[279:292,153:] = 0
    if d == 7593:
        region[155:192,192:] = 0
    if d == 7595:
        region[123:143,:130] = 0
    if d == 7601:
        region[121:140,170:] = 0
        region[210:240,179:] = 0
    if d == 7605:
        region[198:216,171:] = 0
    if d == 7607:
        region[217:242,:133] = 0
    if d==7599:
        region[249:256,177:199]=0
    if d==7601:
        region[211:238,170:]=0
        region[209:235,:98]=0
    if d==7603:
        region[177:215,:116]=0
    if d==7605:
        # The bright triangle inside the bend and the light marker left
        # of the upright toes belong to the set. Count three shafts on
        # either side of the arch, even at its second exposure.
        region[168:213,:134]=0
        region[197:218,147:155]=0
        region[291:304,167:]=0
    if d==7611:
        region[:306,:121]=0
    # The three visible profiles have their own articulated jaw paths.
    # Stop the trunk at the cervical joint, leaving the far foot exposed.
    if d==7588: region[220:,:105]=0
    if d==7589: region[252:,:116]=0
    if d==7591: region[299:,:126]=0
    candidates=collection(region,(25,0,377,338),146 if d>=7605 else 144,175,.82,.33)
    clean=[]
    for ring in candidates:
        x,y=ring.mean(0)/32.
        area=cv.contourArea(ring.astype(np.int32))/1024.
        if area<2.4: continue
        if d==7605:
            (l,t),(r,b)=np.array((ring.min(0),ring.max(0)))/32.
            if l>=154 and r<=180 and t>=232 and b<260: continue
        if d==7588 and 105<x<112 and 229<y<234: continue
        if d==7601 and y<163 and x<128:continue
        if d==7605 and 174<y<222 and (x<130 or x>171):continue
        clean.append(ring)
    return clean


def feet(d, a):
    left = 280 if d<7685 else 348
    if d<=7632:
        left = 370 if d>=7631 else 410
    if d<=7641:
        left = max(left, 291)
    if d in [7661,7662,7663,7664,7682,7683,7684]:
        left = 278
    if d==7627:
        return collection(a,(485,270,488,310),133,152,.22)
    region = a.copy()
    region[210:235,320:390] = 0
    top = 235
    if d in (7633,7634,7635,7636,7637,7638): top = 237
    if d==7647: region[224:284,:317]=0
    if d==7648: region[224:255,:302]=0
    # The tiny crescent west of the turning joint is a sliver of the
    # field, outside the near shaft. It returns with every eighth pose.
    if d==7692: region[248:276,:381]=0
    region[218:237,:360] = 0
    region[(cv.dilate(a,np.ones((7,7),np.uint8)) < 185) &
           (cv.erode(a,np.ones((5,5),np.uint8)) > 89)] = 0
    # At the first right-facing contact the two upper toes darken along
    # their length. Follow the dark margin, including the return to the joint.
    if d==7685:
        toes=region[322:333,390:421]
        np.add(toes,24,out=toes,where=(toes>111)&(toes<162))
    # Use the original surrounding pen as evidence for the narrow toe
    # strokes. At the right-facing landing the upper and lower fillets
    # are separate. Suppress the intermittent dark-film specks between
    # the feet, which never have a bone-bright core.
    if d == 7685:
        toes = region[321:335,390:424]
        near = cv.erode(toes,np.ones((3,3),np.uint8))
        ridge = (toes>102) & (toes<160) & (near<85)
        toes[ridge]=np.maximum(toes[ridge],145)
    return collection(region,(left,top,488,354),145 if 7633<=d<=7638 else 137,
                      182 if 7633<=d<=7638 else 167,.5,.29)


def clasp(d, a):
    region = a.copy()
    if d<=7762:
        region[:282,:266]=0
        region[279:313,:238]=0
    elif d<=7765:
        region[:284,:263]=0
    else:
        region[:286,:267]=0
    # Exclude the right return of the grave separately from the wrist.
    region[328:, :277] = 0
    region[295:309, :220] = 0
    region[310:329,249:270] = 0
    if d in [7764,7765]:
        region[297:308,220:233] = 0
    if d==7767:
        region[306:316,250:257] = a[306:316,250:257]
    level = 161 if d<=7763 else 148
    region[(cv.dilate(a,np.ones((7,7),np.uint8))<196) &
           (cv.erode(a,np.ones((5,5),np.uint8))>89)] = 0
    # Keep the narrow pen divisions in a clasp even when the two toes
    # or fingers are nearer than the distance to the opposite cuff.
    if d==7768: region[:306] = 0
    return collection(region,LIFT[d],level,196 if d<=7763 else 186,.55,.29)


def impact(d,a):
    region = a.copy()
    region[:325,:286]=0
    region[317:343,18:272]=0
    if d<=7617: region[:234,:] = 0
    if d>=7615:
        region[:,:{7615:304,7616:337,7617:372,7618:398,7619:443}[d]]=0
    if d>=7617:
        region[cv.erode(a,np.ones((5,5),np.uint8))>94]=0
        if d==7617: region[290:,:399]=0
        if d>=7618: region[:221,:]=0
    if d<=7616: region[:241,:] = 0
    if d==7615: region[:337,:329] = 0
    if d==7617: region[260:321,:376] = 0
    return collection(region,(0,215,488,360),128 if d>=7617 else 151,157,.21)


def measurements(packet):
    card=[]
    for d,a in original(packet):
        if d in DIVE:
            yield d,dive(d,a)
        if 7588<=d<=7591 and d in DIVE:
            yield 20000+d,profiles(d,a)
        if d in DUST:
            yield d,impact(d,a)
        if d in TURN:
            yield d,feet(d,a)
        if d in LIFT:
            yield d+10000,clasp(d,a)
        if 7807 <= d <= 7924 and (d-7807)%6==0:
            card.append(a)
    # A single stationary title. The two clefs have independent loops and
    # tails. The staff is drawn underneath them in title.hpp.
    a = np.uint8(np.median(np.stack(card), axis=0))
    for key, box, level in ((1,(68,42,423,145),119), (2,(164,152,326,244),126),
                            (3,(111,282,378,322),114)):
        yield key,collection(a,box,level,165,1,.275 if key==1 else .24,scale=8)


def pack(packet, target):
    data = bytearray(b"FRC30-01")
    for key, rings in measurements(packet):
        data.extend(struct.pack("<II",key,len(rings)))
        for points in rings:
            data.extend(struct.pack("<I",len(points)))
            data.extend(points.tobytes())
    checksum=zlib.crc32(data)
    print("curve CRC", hex(checksum), "SHA-256", hashlib.sha256(data).hexdigest(), "bytes", len(data))
    with target.open("xb") as stream:
        stream.write(data)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packet",type=Path)
    parser.add_argument("curves",type=Path)
    args=parser.parse_args()
    pack(args.packet,args.curves)
