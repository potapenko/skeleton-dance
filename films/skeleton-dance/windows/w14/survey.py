"""Measure w14 poses from the approved packet. Only editable curve knots leave this stage."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import struct

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

EDITION = '3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b'
PLANES = 'f82ea6ff969dd6d27e2f4379508e0948985cf291b2e2f58c61b540f96bb6c394'
# Consecutive exposures of one drawing. A change of emphasis marks has
# its own cue, independent of the repeated pose.
HOLDS = [(3261,3265),(3265,3267),(3267,3269),(3269,3273),
         (3277,3295),(3295,3297),(3297,3299),(3299,3301),
         (3301,3307),(3310,3316),(3321,3326),(3333,3341),
         (3367,3382),(3385,3397)]
SCALE = 4


def original(packet):
    metadata = json.loads((packet/'packet.json').read_text())
    if metadata['window']['source'] != EDITION or metadata['window']['assignment']['id'] != 'w14':
        raise ValueError('Expected w14 of the supplied film')
    rows = list(csv.DictReader((packet/'timeline.csv').read_text().splitlines()))
    movie = cv.VideoCapture(str(packet/'original.mkv'),cv.CAP_FFMPEG,[cv.CAP_PROP_N_THREADS,1])
    planes = hashlib.sha256()
    pictures = {}
    for i,row in enumerate(rows):
        ok,frame = movie.read()
        d = int(row['source_drawing'])
        if not ok or d != 3249+i or frame.shape != (360,488,3):
            raise ValueError('Incomplete reference')
        a = frame[:,:,0].copy()
        planes.update(a)
        if row['ownership']=='owned':
            pictures[d]=a
    movie.release()
    if planes.hexdigest()!=PLANES or list(pictures)!=list(range(3261,3397)):
        raise ValueError('Reference planes changed')
    return pictures


def median(samples):
    return np.median(np.stack(samples),axis=0).astype(np.uint8)


def poly(vertices):
    region = np.zeros((360,488),np.uint8)
    cv.fillPoly(region,[np.array(vertices,np.int32)],1)
    return region > 0


def rect(x,y,r,b):
    return poly([(x,y),(r,y),(r,b),(x,b)])


def level(a,margin):
    result = np.full(a.shape,-80,np.float32)
    result[margin] = a[margin]
    return result


def loops(field,minimum=.5,accuracy=.27):
    """Locate signed crossings at quarter-pixel resolution, then fit knots.
    Keep the nested rings (openings in the ink) with their winding.
    """
    x,y,w,h = cv.boundingRect(np.uint8(field > 0))
    if not w:
        return []
    l,t = max(0,x-3),max(0,y-3)
    sub = field[t:y+h+3,l:x+w+3].astype(np.float32)
    # Leave the actual gate edge open during fitting, so a cropped head
    # does not acquire an artificial line along the frame.
    sub = cv.copyMakeBorder(sub,2,2,2,2,cv.BORDER_REPLICATE)
    large = cv.resize(sub,None,fx=SCALE,fy=SCALE,interpolation=cv.INTER_CUBIC)
    # A cubic filter alone rings on a steep negative boundary. Permit
    # a crossing only where a positive observation actually exists.
    measured=cv.resize(np.uint8(sub>0),None,fx=SCALE,fy=SCALE,interpolation=cv.INTER_NEAREST)
    cover=(large>0)&(cv.dilate(measured,np.ones((5,5),np.uint8))>0)
    borders = cv.findContours(np.uint8(cover),cv.RETR_LIST,cv.CHAIN_APPROX_SIMPLE)[0]
    result = []
    for border in borders:
        if cv.contourArea(border)<minimum*SCALE**2:
            continue
        curve = cv.approxPolyDP(border,accuracy*SCALE,True).reshape(-1,2)
        if len(curve)<3:
            continue
        curve = (curve+.5)/SCALE+(l-2,t-2)
        result.append(curve)
    return result


# Bounding regions limit the search to visible bone, particularly across
# the white top of the marker. Their edges are not used as artwork.
def bone_field(k,a,empty):
    left,top,right,bottom = {
        3261:(86,140,202,319),3265:(79,140,202,319),
        3267:(78,140,203,319),3269:(67,140,202,319),
        3273:(85,122,197,296),3274:(86,92,273,288),
        3275:(76,66,276,240),3276:(73,54,272,195),
        3277:(65,30,280,193),3295:(85,24,301,194),
        3297:(111,16,331,194),3299:(146,17,352,194),
        3301:(165,18,379,194),3307:(167,11,379,194),
        3308:(173,0,382,194),3309:(175,0,381,194),
        3310:(175,0,384,194),3316:(176,0,370,194),
        3317:(155,0,362,194),3318:(150,10,358,194),
        3319:(100,25,352,194),3320:(47,41,346,194),
        3321:(0,48,346,195),3326:(21,56,320,196),
        3327:(78,32,304,196),3328:(142,0,282,230),
        3329:(147,0,324,232),3330:(143,0,413,247),
        3331:(137,0,487,261),3332:(119,0,453,300)
    }[k]
    available = rect(left,top,right,min(bottom,189) if k>3276 else bottom)
    if k<=3274:
        available &= ~rect(169,190,300,217)
        available &= ~rect(199,195,300,305)
        if k<3273:
            available &= poly([(left,140),(202,140),(202,267),(174,321),
                               (111,321),(99,277),(79,254),(93,221),(left,205)])
        elif k==3274:
            available |= rect(214,170,274,189)
    if k==3275:
        available &= ~rect(70,212,145,246)
        available &= ~rect(164,191,298,246)
        available |= poly([(146,198),(164,193),(182,201),(196,210),(196,226),
                           (186,222),(186,238),(170,240),(156,219),(146,209)])
    if k==3276:
        available &= ~rect(164,191,300,224)
        available &= ~rect(66,188,148,200)
    if k>=3277:
        # Clear the left cross and the plateau of the stone.
        if k<=3319 or k>=3326:
            available &= ~rect(0,156 if k not in (3318,3326) else 164,165,201)
        if k==3320:
            available &= ~rect(0,178,170,198)
        if k==3321:
            available &= ~rect(0,189,40,199)
    y = a.astype(np.float32)
    peak = np.percentile(y[available],98.5)
    factor = np.median(y[65:135,45:68])/np.median(empty[65:135,45:68])
    sky = cv.GaussianBlur(empty,(5,5),1.2).astype(np.float32)*factor
    sky[:,174:] = sky[:,173:174]
    sky[:,212:] = np.minimum(sky[:,212:],.48*peak)
    threshold = np.maximum(peak*.606, np.minimum(sky+18,.77*peak))
    if k<=3274:
        threshold[209:,:172]=peak*.714
        threshold[217:290,170:200]=peak*.48
    if k==3275:
        threshold[188:,:172]=peak*.694
    if k in (3309,3310):
        threshold[:42,184:296]=peak*.507
    if k in (3295,3297,3299):
        threshold[:87,209:340]=peak*.574
    if k>=3307:
        threshold[:100,276:443]=peak*.565
    if k in (3320,3321,3326,3327):
        fingertips = {3320:(55,134,88,174),3321:(0,151,54,189),
                      3326:(26,105,54,141),3327:(83,55,116,103)}[k]
        threshold[rect(*fingertips)]=.544*peak
    if k>=3316:
        # Thin bone loses as much as half its apparent brightness when
        # the hand turns edge-on. Only follow a light ridge bracketed by
        # ink. A fixed white threshold breaks the ribs on the return.
        dark=cv.erode(y,np.ones((5,5),np.uint8))
        ridge=cv.GaussianBlur(y,(9,9),2)
        # Follow the inside return of a bone. Ignore compression echoes
        # that lie outside the two surrounding strokes.
        rise=np.zeros_like(y)
        for dx,dy in [(1,0),(0,1),(1,1),(1,-1)]:
            pos=[np.roll(y,(i*dy,i*dx),axis=(0,1)) for i in (1,2,3)]
            neg=[np.roll(y,(-i*dy,-i*dx),axis=(0,1)) for i in (1,2,3)]
            rise=np.maximum(rise,y-np.maximum(np.minimum.reduce(pos),np.minimum.reduce(neg)))
        rim=(dark<peak*.36)&(y>ridge+11)&(rise>30)
        if k<3326:
            rim &= rect(262,0,358,94)
        else:
            rim &= rect(135,49,286,155)|rect(270,0,444,100)|rect(86,107,167,155)
        if k==3330:
            rim &= ~rect(309,46,420,125)
        threshold[:168,:] = np.where(rim[:168,:],
                 np.minimum(threshold[:168,:],np.maximum(ridge[:168,:]+6,peak*.458)),
                 threshold[:168,:])
        if k>=3326:
            rib = rect(173,49,278,153)
            threshold[rib]=np.minimum(threshold[rib],peak*.614)
            if k in (3326,3327,3328,3329):
                threshold[rib&rim]=np.minimum(threshold[rib&rim],peak*.50)
        if k>=3330:
            if k==3330:
                threshold[:26,284:351]=np.minimum(threshold[:26,284:351],peak*.48)
            elif k==3331:
                threshold[:38,323:398]=np.minimum(threshold[:38,323:398],peak*.46)
            else:
                threshold[:49,365:446]=np.minimum(threshold[:49,365:446],peak*.451)
    if k<=3269:
        if k!=3261:
            threshold[136:231,78:170]=np.minimum(threshold[136:231,78:170],peak*.613)
    n,c,s,_ = cv.connectedComponentsWithStats(np.uint8((y>threshold)&available))
    # A selected light island has a dark bounding line and a pale core.
    # In particular, a grass gap within the elbow is not part of the arm.
    strong = cv.dilate(np.uint8(y<.49*peak),np.ones((5,5),np.uint8))
    admitted = np.bincount(c[strong>0],minlength=n)
    high = np.bincount(c[y>peak*.755],minlength=n)
    valid = (s[:,4]>=2)&(admitted>=np.minimum(s[:,4]*.44,np.sqrt(s[:,4])*1.7))
    valid &= (high>0) | ((s[:,4]<28)&(admitted>=s[:,4]*.81))
    valid[0]=False
    for j in np.nonzero(valid)[0]:
        x,v,w,h,area = s[j]
        if x<178 and v>142 and k>=3275 and area<16 and v<185:
            valid[j]=False
        if k<=3274 and v>170 and x<172:
            if ((area>615 and k!=3274) or (area>22 and admitted[j]<.67*area and
                            np.median(y[c==j])<peak*.85)):
                valid[j]=False
        if k==3275 and x>163 and v>195 and area>85:
            valid[j]=False
        if k<=3274 and x>212 and v>=176:
            valid[j]=False
        if k in (3275,3276) and x<119 and v>140 and w<14 and h<10:
            valid[j]=False
        if x<left or v<=top and top>0:
            if area<100 and k not in (3316,3317):
                valid[j]=False
    inside = valid[c]
    if k>=3316:
        inside[:164] |= ((y>threshold)&available&rim)[:164]
        if k>=3326:
            inside[153:184,250:] = False
        if k==3330:
            inside[75:,:165]=False
            inside[153:189,164:170] = y[153:189,164:170]>peak*.81
            inside[38:74,325:405]=False
            inside[:51,345:407]=((y>threshold)&available)[:51,345:407]
        if k in (3331,3332):
            inside[128:179,305:]=False
    if k<=3273:
        # Restrict the light ground at the left of the hanging arm.
        outside={
            3261:[(90,212),(109,215),(109,233),(97,243),(100,256),
                  (105,265),(105,287),(108,301),(68,301),(68,211)],
            3265:[(83,210),(105,215),(105,235),(92,243),(101,262),
                  (105,290),(69,289),(69,211)],
            3267:[(83,210),(100,218),(100,236),(91,249),(99,263),
                  (107,293),(67,290),(67,211)],
            3269:[(66,213),(100,218),(96,239),(81,248),(95,260),(104,288),(65,289)],
            3273:[(78,171),(102,181),(105,201),(105,216),(106,230),
                  (93,266),(81,276)]}
        inside &= ~poly(outside[k])
    if k==3321:
        inside &= ~poly([(29,52),(111,52),(87,133),(100,157),(106,164),(93,171),(79,175),(76,137),(33,110)])
    if k==3273:
        # Palm straddling the stone edge.
        fingers=poly([(159,255),(167,244),(193,233),(194,269),(174,282),(163,279)])
        threshold[fingers]=.482*peak
        inside[fingers]=True
    if k==3274:
        # The swing past the cross joins the upper and lower shaft.
        swing=poly([(91,235),(100,224),(120,201),(131,175),(142,170),(191,179),
                    (186,185),(157,188),(140,198),(105,228),(114,242),(136,258),
                    (161,269),(172,269),(169,285),(145,276),(126,262),(108,247),(92,242)])
        threshold[swing]=.717*peak
        inside[swing]=True
    if k>=3328:
        inside[125:,282:]=False
    if k==3331:
        inside[:,405:] &= (np.arange(360)[:,None]<37)
    if k>=3275:
        inside[187:196,250:300]=False
    if k<=3273:
        inside[313:,:]=False
        inside[204:249,190:209]=False
    if k>=3277:
        inside[185:190,249:]=False
    if k==3330:
        inside &= ~poly([(146,108),(171,110),(185,127),(201,135),(186,159),(145,155)])
    if k in (3265,3267):
        inside[:169,60:122] &= y[:169,60:122]>peak*.74
        inside[158:199,159:173] = False
    if k>=3326:
        inside[176:190,240:]=False
    active = level(y-threshold,available)
    field = np.where((active>0)&~inside,-40,active)
    if k>=3326:
        # The foot emerges below the stone. Its brightness approaches grass
        # on the far side, so follow the actual ankle, tibia and toe ends.
        select=rect(160,316,171,327) if k==3326 else np.zeros_like(available)
        if k>=3328 and k<3332:
            lip={3328:156,3329:153,3330:148,3331:144}[k]
            select |= poly([(166,175),(174,176),(171,246),(161,222),(lip,218),(lip,205),(164,201)])
        if k==3332:
            # Paired tibia under the cropped thigh.
            select |= poly([(143,203),(159,201),(167,184),(174,184),
                            (172,285),(159,286),(161,269),(163,250),(155,218),(141,215)])
        contact = level(y-peak*(.676 if k==3326 else .722),select)
        n,labs,stats,_ = cv.connectedComponentsWithStats(np.uint8(contact>0))
        keep=(stats[:,4]>=4)&(stats[:,4]<=1000)
        keep[0]=False
        points = np.bincount(labs[y<.8*peak],minlength=n)
        keep &= points < stats[:,4]*.75
        if k==3326:
            keep |= (stats[:,0]>155)&(stats[:,4]>12)
        if k==3332:
            keep |= (stats[:,1]>265)&(stats[:,4]>7)
        keep[0]=False
        field=np.maximum(field,np.where((contact>0)&~keep[labs],-41,contact))
    # Reject disconnected traces of the sky outside the body. Use the
    # hand's own neighbouring phalanges as a seed at a folded fingertip.
    attached=surround(field>0,2)
    n,components,stats,_=cv.connectedComponentsWithStats(np.uint8(attached))
    count=np.bincount(components[field>0],minlength=n)
    select=count>=17
    if k in (3319,3320,3321,3330,3331,3332):
        select |= (stats[:,0]>273)&(stats[:,1]<100)&(count>=2)
    select[0]=False
    if k<3316:
        return objects(level(field,select[components]),2.45)
    return objects(level(field,select[components]),2.05)


def grip(k,a):
    # Three high fingertips against a bright cap. Trace each patch
    # enclosed by its own stroke, independent of the lower hand.
    field = a.astype(np.float32)-128
    cut = level(field,rect(217,173,276,213))
    n,c,s,_ = cv.connectedComponentsWithStats(np.uint8(cut>0))
    ids = [j for j in range(1,n) if s[j,4]<=(169 if k==3274 else 85)
           and s[j,4]>=2 and 222<=s[j,0]<268 and s[j,1]>=176]
    # Preserve the two subsegments of each digit with their common
    # outline even when a nearly white nail touches the cap.
    return level(cut,np.isin(c,ids))


def hold(pictures,k):
    for start,end in HOLDS:
        if start<=k<end:
            return median([pictures[d] for d in range(start,end)])
    return pictures[k]


def objects(field,min_area=1,seeds=None):
    n,ids,stats,_ = cv.connectedComponentsWithStats(np.uint8(field>0))
    keep = stats[:,4]>=min_area
    if seeds is not None:
        keep &= np.bincount(ids[seeds],minlength=n)>0
    keep[0]=False
    return np.where((field>0)&~keep[ids],-32,field)


def surround(region,distance):
    return cv.dilate(region.astype(np.uint8),cv.getStructuringElement(
        cv.MORPH_ELLIPSE,(2*distance+1,)*2))>0


# Centre and half-axes of the moving skull search. This also supplies
# the local frame of the ivory lighting. The skull itself is not an ellipse.
HEAD = {
    3261:(130,182,40,37),3265:(122,181,40,37),3267:(122,181,40,37),
    3269:(111,182,40,37),3273:(130,164,40,39),3274:(149,132,41,36),
    3275:(160,106,41,37),3276:(160,93,42,37),3277:(168,73,42,36),
    3295:(197,64,42,37),3297:(230,57,41,37),3299:(268,60,43,37),
    3301:(294,60,38,35),3307:(298,52,37,36),3308:(306,41,38,37),
    3309:(314,31,39,37),3310:(318,29,40,39),3316:(304,53,43,37),
    3317:(266,86,42,38),3318:(197,110,43,37),3319:(152,124,44,36),
    3320:(97,141,43,37),3321:(31,153,43,38),3326:(66,112,39,41),
    3327:(122,78,38,42),3328:(190,46,38,43),3329:(280,18,38,42),
    3330:(372,3,35,42),3331:(446,-7,34,38)
}


def pen(k,a,field):
    y = a.astype(np.float32)
    near = surround(field>0,2)
    peak = np.percentile(y[field>0],94)
    # The socket, nose and occluded tooth line are blocked with ink,
    # whereas the gaps between ribs show the stage.
    if k in HEAD:
        x,b,w,h = HEAD[k]
        v,u=np.ogrid[:360,:488]
        near |= ((v-b)/h)**2+((u-x)/w)**2<1
    strength = np.minimum(peak*.415,cv.GaussianBlur(y,(11,11),2.5)-13)
    if k in HEAD:
        strength[((v-b)/h)**2+((u-x)/w)**2<.96]=peak*.42
    if k<=3275:
        strength[218:,:167] = peak*.56
        strength[210:,170:203] = peak*.215
        strength[168:211,219:278] = peak*.47
        if k<=3273:
            # Select the dark arch over the cap, including the return
            # over the first phalanx. Exclude the smooth sky behind it.
            near |= rect(221,180,266,200)
            strength[179:191,219:267]=75
            strength[191:202,219:267]=99
    if k>=3326:
        strength[282:,:170] = peak*.465
    if k>=3316:
        # Recover the photographed outer lines, including the low-
        # contrast far side of the hand.
        strength[:163]=np.maximum(strength[:163],peak*.308)
    if k>=3330:
        strength[:90,300:447]=np.minimum(strength[:90,300:447],peak*.276)
    ink=level(strength-y,near)
    if k<=3274:
        cap=rect(219,178,272,210)
        contact=surround((field>0)&cap,3)
        ink[cap&~contact]=-50
        if k==3274:
            ink[cap&contact]=111-y[cap&contact]
    return objects(ink,2.3)


# Over the disc the white chin and skull have nearly the same value as
# the sky. Survey each inside the outer ink in local head coordinates.
FLIGHT = {3335:(0,209,57,297),3336:(26,198,106,280),
          3337:(75,191,150,269),3338:(112,185,182,255),
          3339:(146,187,213,248),3340:(175,188,241,243),
          3341:(205,187,269,244),3342:(227,190,274,234)}


def flight(k,a):
    x,t,r,b=FLIGHT[k]
    region=rect(x,t,r,b)
    y=a.astype(np.float32)
    if k<3337 or k>=3341:
        return objects(level(y-122,region),1.45)
    # Disconnected bone islands on the far side of the jaw are
    # surrounded by the high field of the moon. Use the enclosing line.
    field = level(y-133,region)
    n,ids,stats,centres=cv.connectedComponentsWithStats(np.uint8(field>0),connectivity=4)
    keep = np.ones(n,bool)
    for j in range(1,n):
        l,p,w,h,area=stats[j]
        if l==x or p==t or l+w>r or p+h>b or area<2:
            keep[j]=False
    return objects(level(field,keep[ids]),2.6)


def branch(stand):
    y=stand.astype(np.float32)
    field = 56-y
    # The shaft reappears on both sides of the talons. Continue its
    # top and underside only in the short span covered by the grip.
    v,u = np.ogrid[:360,:488]
    top = (276-(u-208)*.069)
    bottom = (300-(u-208)*.032)
    field = np.where((u>=208)&(u<274)&(v>=252)&(v<310),
                     np.minimum(v-top,bottom-v)*25,field)
    visible = (v<74) | (u>339) | (v>=254) | ((u<120)&(v>210))
    field = level(field,visible)
    # Wood is continuous through the thin fork and the upper wirelike
    # offshoots. Preserve the winding openings under the perch.
    return objects(field,1.65)


def owl(k,a):
    # The twig behind the feet is a separate, persistent object.
    y=a.astype(np.float32)
    u,v=np.meshgrid(np.arange(488),np.arange(360))
    if k in (3333,3341):
        inside = rect(162 if k==3341 else 176,117,325,275)
        inside &= ((u-245)**2+(v-206)**2<120**2)
        inside &= (v<258)|(abs(u-245)<(83 if k==3341 else 52)-(v-258)*1.75)
        inside |= (abs(u-245)<(35 if k==3341 else 21))&(v>=265)&(v<281)
        depth = 110-y
        if k==3341:
            inside &= ~rect(162,253,180,280)
            inside &= ~rect(308,266,325,280)
        else:
            inside &= ~rect(176,256,191,280)
        chin = rect(228,288,262,323) if k==3333 else rect(214,288,275,330) & ((u-245)**2+(v-206)**2<124**2)
        wing = objects(level(depth,inside|chin),2)
        if k==3341:
            # The missile occludes the breast completely at this point.
            wing[190:244,202:270]=90
        return wing
    inside = rect(174,98,291,305) & ((u-245)**2+(v-206)**2<119**2)
    margins = ((v<265) | ((u>=212)&(u<271)&(v<305)))
    head = {3367:(246,136,47,40),3382:(228,139,46,40),3383:(224,142,46,41),
            3384:(219,147,44,42),3385:(214,151,44,43)}[k]
    x,z,w,h=head
    face = ((u-x)/w)**2+((v-z)/h)**2<1.
    # Pale, fine pen strokes lose contrast much earlier than dark plumage.
    depth = np.where(face,110.,141.)-y
    inside &= ((v>190)|((u>=175)&(u<292)))
    if k==3385:
        inside &= ((v>183)|((u>=175)&(u<=255)))
    inside &= (v<=181)|(u>=191)
    inside &= (v<241)|(u>202)
    if k==3385:
        inside &= (u>=176)&(v>=109)
    margins &= (v<278)|(v>=294)
    return objects(level(depth,inside&margins),1.4)


def crossing(k,a,stage):
    # Where the opening crosses the eyes, the light islands evidence
    # which side of the foreground feather covers the iris. Only take
    # observed darkening relative to the later still face, allowing the
    # end to meet the existing ink. Never cut holes in the held gaze.
    source = a.astype(np.float32)
    limit = rect(200,97,285,180)
    if k==3363:
        limit &= rect(205,103,283,177)
    if k==3364:
        limit &= rect(205,102,281,159)
    if k==3365:
        limit &= rect(208,96,275,128)
    field = level(110-source,limit)
    dark = (source<106)&limit
    # Hold two separate moving layers. Fine contrast fluctuations in
    # the black silhouette are not individual shaft ends.
    delta = dark & (stage.astype(np.float32)-source>40)
    strong = objects(level(110-source,delta),5)>0
    return level(field,surround(strong,2))


def burst(k,a,stage,flight_key=None):
    y=a.astype(np.float32)
    v,u=np.ogrid[:360,:488]
    radius=np.hypot(u-245,v-206)
    # Threshold relative to the local material. The disc disappears earlier
    # than the corners. Keep separate islands and all enclosed pores.
    threshold=np.where(radius<123,113,np.clip(.47*stage+9,39,71))
    if k==3342:
        threshold[:,:]=108
        threshold[radius>121]=53
    if 3344<=k<=3348:
        threshold[:,:]=42
    if 3357<=k<=3363:
        threshold=np.where(radius<122,105,46)
    if k==3348:
        threshold[:,:]=45
    if k==3343:
        threshold[(v<48)|(u>404)]=-1
    if k<=3343:
        threshold[radius>(115 if k==3342 else 178)] = -1
        if k==3342:
            threshold[285:357,184:282]=np.where((radius<123)[285:357,184:282],101,43)
            threshold[(v>=267)&(v<315)&((u<201)|(u>285))&(stage<54)] = -1
    if k<=3343:
        threshold[(v>=267)&(v<311)&((u<193)|(u>286))&(stage<53)] = -1
    if 3342<=k<=3343:
        # The perch does not move with the burst. Remove its contours
        # instead of translating them across the moon on subframes.
        threshold[(stage<54)&(v>=257)&(radius>103)] = -1
    if k>=3361:
        # The exposed owl is behind the cloud. Its ink is independent
        # of the holes in the cloud and cannot move with them.
        clear={3361:19,3362:24,3363:35,3364:39,3365:48,3366:55,
               3367:52,3368:58,3369:130,3370:130}[k]
        threshold[((u-243)**2 + ((v-208)*.62)**2 < clear**2)] = -1
        if k>=3362:
            threshold[(stage<68)&(y>=stage-19)&(radius<122)] = -1
        if k>=3364:
            threshold[(stage<63)&(y>=stage-15)&(radius<121)] = -1
    if k>=3367:
        threshold[((v>262)&(u>297)) | ((u>321)&(v<55))]=-1
        threshold[(stage<52)&(y>=stage-14)] = -1
        threshold[((u>171)&(u<296)&(v>91)&(v<288))] = -1
        threshold[(v<63)&(stage<62)] = -1
    if k in (3367,3368):
        threshold[(v>261)&(stage<70)&(y>=stage-17)]=-1
        threshold[(u>334)&(v>231)&(v<286)&(y>29)] = -1
    if k==3369:
        threshold[u.repeat(360,axis=0)>85] = -1
    if k==3370:
        threshold[(u>19)|(v<307)] = -1
    # Remove stationary actor ink from the measured cloud. The separate
    # figure and its support are projected underneath it.
    if 3361<=k<=3366:
        # The skull is a foreground actor with its own motion channel.
        # Do not send its interior seam off on a feather trajectory.
        skin=flight(6701-k,flight_key)
        blocked=np.zeros_like(a)
        cv.fillConvexPoly(blocked,cv.convexHull(cv.findNonZero(np.uint8(skin>0))),1)
        threshold[cv.dilate(blocked,np.ones((4,4),np.uint8))>0]=-1
    if k in (3362,3363,3364,3365,3366):
        empty=(stage<74)&(radius<123)
        threshold[empty&(v<173)&(u>200)&(u<291)] = -1
        threshold[(v>=265)&(stage<63)&(radius<113)]=-1
        if k==3363:
            threshold[(v>=116)&(v<180)&(u>212)&(u<282)]=-1
        if k>=3364:
            threshold[(v>=108)&(v<180)&(u>211)&(u<275)]=-1
    return objects((threshold-y).astype(np.float32),1.6)


# Landmarks in camera units. Near and far are the carrying and free
# hands respectively. Keep their identity through the overarm rotation.
# shoulder, near elbow, near grip, far elbow, far grip, sternum, hip, toe.
PINS = {
    3261: [(109,246),(112,305),(169,267),(183,212),(243,190),(155,252),(162,296),(162,296)],
    3265: [(105,245),(113,306),(168,268),(183,212),(243,190),(155,252),(162,296),(162,296)],
    3267: [(102,249),(118,307),(171,267),(183,212),(248,193),(155,254),(162,296),(162,296)],
    3269: [(94,253),(112,307),(169,267),(183,212),(243,190),(152,253),(162,296),(162,296)],
    3273: [(114,216),(97,283),(168,269),(174,200),(244,191),(157,224),(169,259),(169,259)],
    3274: [(135,181),(99,236),(171,269),(206,187),(239,187),(189,181),(169,226),(169,226)],
    3275: [(145,153),(88,203),(165,205),(221,171),(248,146),(202,157),(178,192),(178,192)],
    3276: [(147,137),(85,173),(161,163),(258,143),(251,118),(211,144),(186,188),(186,188)],
    3277: [(142,126),(81,139),(160,119),(267,90),(243,86),(214,123),(208,184),(208,184)],
    3295: [(172,103),(103,110),(190,92),(285,95),(265,74),(224,112),(207,184),(207,184)],
    3297: [(193,97),(126,93),(207,81),(309,109),(285,68),(240,125),(208,184),(208,184)],
    3299: [(217,87),(161,81),(244,63),(339,112),(307,57),(255,128),(209,184),(209,184)],
    3301: [(229,81),(179,74),(272,53),(363,111),(323,58),(257,135),(209,184),(209,184)],
    3307: [(230,80),(185,59),(277,44),(361,109),(329,50),(258,136),(209,184),(209,184)],
    3308: [(231,79),(196,48),(284,37),(366,95),(335,39),(259,137),(209,184),(209,184)],
    3309: [(231,78),(201,36),(293,25),(364,81),(341,27),(259,137),(209,184),(209,184)],
    3310: [(231,78),(208,28),(298,19),(367,64),(347,19),(259,137),(209,184),(209,184)],
    3316: [(232,77),(203,79),(279,66),(350,73),(337,20),(258,136),(209,184),(209,184)],
    3317: [(211,75),(174,110),(240,96),(342,76),(330,28),(248,130),(207,184),(207,184)],
    3318: [(201,73),(167,151),(176,126),(317,84),(325,38),(249,107),(207,184),(207,184)],
    3319: [(185,88),(153,160),(133,142),(297,95),(317,50),(241,107),(207,184),(207,184)],
    3320: [(166,96),(143,171),(78,164),(275,91),(306,58),(227,96),(207,184),(207,184)],
    3321: [(135,113),(107,177),(26,181),(265,92),(298,65),(203,92),(205,184),(205,184)],
    3326: [(169,93),(118,144),(47,133),(246,105),(284,85),(229,97),(202,181),(164,320)],
    3327: [(185,86),(147,124),(99,90),(249,101),(274,91),(236,103),(199,181),(149,326)],
    3328: [(188,93),(165,85),(165,55),(243,97),(259,92),(240,106),(195,180),(134,326)],
    3329: [(206,72),(225,51),(255,27),(179,98),(211,91),(251,104),(194,180),(124,330)],
    3330: [(252,69),(276,46),(302,15),(176,95),(203,108),(212,103),(192,180),(112,338)],
    3331: [(271,90),(309,64),(360,14),(180,73),(186,126),(217,113),(184,180),(106,341)],
    3332: [(277,105),(341,70),(402,29),(184,67),(151,103),(232,111),(177,180),(98,348)]
}


def scenery(p):
    # Use the exposed stage below each performer. Register the actual
    # break in the rails, forked trunk, inscriptions and grass marks.
    stage = hold(p,3261).astype(np.float32)
    clear = hold(p,3310).astype(np.float32)
    stage[128:,:172] = clear[128:,:172]
    stage[183:201,205:278] = p[3287][183:201,205:278]
    y,x=np.ogrid[:360,:488]
    left = (x<=167)&(y>151)&(y<246)&((x>36)|(y<190))&((x>74)|(y<211))
    right = (x>=323)&(y>129)&(y<256)&((x<436)|(y<192))
    hedge = objects(level(61-stage,left|right),3)
    posts = objects(level(38-stage,left|right),4)
    trunk = (x<74)&(y<190)
    bark = objects(level(cv.GaussianBlur(stage,(25,25),6)-stage-9,trunk),4)
    slab = (x>174)&(x<297)&(y>=209)&(y<331)
    lawn = ((x>=65)&(x<171)&(y>202))|((x>301)&(x<427)&(y>224))
    lawn |= ((x>=145)&(x<310)&(y>323))
    broad = cv.GaussianBlur(stage,(31,31),6.)
    shadow = objects(level(broad-stage-10,lawn),3.6)
    highlight = objects(level(stage-broad-14,lawn),4)
    writing = objects(level(broad-stage-6,slab&(x>=179)&(x<=295)&(y>=216)&(y<=320)),2.4)
    sprig = objects(level(33-stage,((y>303)&((x>134)&(x<324)))&
                        ((x<173)|(x>298)|(y>345)|((broad-stage)>8))),3)
    chips = objects(level(stage-74,rect(209,342,276,359)),5)
    return [hedge,posts,bark,shadow,highlight,writing,sprig,chips]


def accents(k,a):
    y=a.astype(np.float32)
    v,u = np.ogrid[:360,:488]
    if k<3300:
        limit = ((u-165)/65)**2+((v-64)/60)**2
        search = (limit>.74)&(limit<1.69)&((v<79)|((u<128)&(v<124)))
        search &= ~rect(216,63,282,99)
    elif k<3341:
        search = {3336:rect(0,193,31,281),3337:rect(34,187,95,273),
                  3338:rect(44,180,119,263),3339:rect(113,184,155,256),
                  3340:rect(146,184,184,248)}[k]
    else:
        search = ((((u-211)/65)**2+((v-151)/62)**2)>.62)&rect(136,74,289,227)
        search &= ~rect(191,170,267,230)
    if k>=3387:
        # The limb of the moon has similar local contrast. Isolate the
        # eight short rays from their quiet neighbours.
        search &= ((u-244)**2+((v-206)*.98)**2<121**2)
        search &= (v<184)|(u<204)
    response = cv.GaussianBlur(y,(15,15),3)-y
    field=level(response-(22 if k>3384 else 14),search)
    n,c,s,_=cv.connectedComponentsWithStats(np.uint8(field>0))
    keep = (s[:,4]>=(5 if k<3300 else 3))&(s[:,4]<80)
    if 3336<=k<=3340:
        l,t,r,b=FLIGHT[k]
        keep &= (s[:,0]+s[:,2]<l+7)|(s[:,1]>b-4)
    if k>=3387:
        keep &= (s[:,2]<=11)&(s[:,3]<=11)
        keep &= (s[:,0]>144)&(s[:,1]>81)
        if ((k-3387)//2)%2:
            keep &= ~((s[:,0]>261)&(s[:,1]<179)&(s[:,1]>155))
            keep &= ~((s[:,0]>=152)&(s[:,1]>171)&(s[:,1]<191))
    keep[0]=False
    return np.where((field>0)&~keep[c],-12,field)


def key(k):
    return next((i for i,j in HOLDS if i<=k<j),k)


def register(curves,kind,k,table):
    # Endpoints and all local turns on both sides of every opening.
    # Do not equate a connected mass to a single feather.
    for j,path in enumerate(curves):
        area = cv.contourArea(path.astype(np.float32),oriented=True)
        side = 'left' if path[:,0].mean()<245 else 'right'
        table.append([kind,k,j,side,'outer' if area<0 else 'hole',
                      *path.min(0),*path.max(0),round(abs(area),3),
                      ' '.join('%g,%g'%tuple(p) for p in path)])


def ruff(wing,k,records):
    # Signed turns at a constant distance along the boundary. Save
    # tips AND returns. The tangent alone does not name a hidden shaft.
    paths = cv.findContours(np.uint8(wing>0),cv.RETR_EXTERNAL,cv.CHAIN_APPROX_NONE)[0]
    for j,path in enumerate(paths):
        if len(path)<24:
            continue
        contour=path[:,0,:].astype(float)+.5
        left = np.roll(contour,4,axis=0)-contour
        right = np.roll(contour,-4,axis=0)-contour
        turn=np.arctan2(left[:,0]*right[:,1]-right[:,0]*left[:,1],-(left*right).sum(1))
        ids=[]
        for i in np.argsort(-abs(turn)):
            if abs(turn[i])<.68:
                break
            if all(min(abs(i-z),len(turn)-abs(i-z))>3 for z in ids):
                ids.append(i)
        for i in sorted(ids):
            x,y=contour[i]
            if k in (3333,3341):
                if y<149 or y>265 and y<300: continue
            elif y<125 or y>190: continue
            axis={3333:246,3341:246,3367:245,3382:230,3383:222,3384:215,3385:212}[k]
            records.append([k,j,i,'left' if x<axis else 'right',
                            'tip' if turn[i]>0 else 'return',x,y,round(turn[i],3)])


def survey(p,record):
    stage = median([p[k] for k in range(3371,3382)])
    empty = hold(p,3310)
    for i,field in enumerate(scenery(p)):
        record(1,i,'set',loops(field,1.15,.41))
    record(2,0,'perch',loops(branch(stage),.8,.28))
    for k in PINS:
        # Last position extrapolates clip exit only. It never paints
        # another head into the last follow-through.
        record(k,5,'joints',[np.array(PINS[k]+[HEAD.get(k,(520,-25))[:2]])])
        a=hold(p,k)
        body=bone_field(k,a,empty)
        if k<=3274:
            body=np.maximum(body,grip(k,a))
        record(k,0,'ivory',loops(body,.42,.265))
        record(k,1,'pen',loops(pen(k,a,body),.43,.265))
    for k in FLIGHT:
        face=flight(k,p[k])
        record(k,0,'projectile',loops(face,1.3,.24))
        opaque=surround(face>0,2)
        if 3335<=k<3342:
            u,v=np.meshgrid(np.arange(488),np.arange(360))
            x,y,rx,ry={3335:(4,258,16,15),3336:(53,244,18,15),
                       3337:(99,232,17,13),3338:(134,223,14,12),
                       3339:(167,218,12,11),3340:(195,216,12,10),
                       3341:(228,216,14,10)}[k]
            opaque |= ((u-x)/rx)**2+((v-y)/ry)**2<1
        dark=level(111-p[k].astype(np.float32),opaque)
        record(k,1,'sockets',loops(dark,.35,.25))
    turns=[]
    for k in [3333,3341,3367,3382,3383,3384,3385]:
        a=stage if k==3367 else (median([p[3385],p[3386]]) if k==3385 else hold(p,k))
        field=owl(k,a)
        record(k,2,'owl',loops(field,.32,.235))
        ruff(field,k,turns)
    for k in [*range(3342,3349),*range(3357,3371)]:
        field=burst(k,p[k],stage,p.get(6701-k))
        record(k,3,'plumage',loops(field,.8,.32))
    for k in (3363,3364,3365):
        record(k,6,'crossing',loops(crossing(k,p[k],stage),1.25,.29))
    for k in [3277,3287,3336,3337,3338,3339,3340,3387,3390]:
        record(k,4,'marks',loops(accents(k,p[k]),.62,.27))
    return turns


def make(packet,output,ledger=None):
    p=original(packet)
    archive=bytearray(b'W14.1001')
    entries=[]
    def record(k,layer,name,curves):
        archive.extend(struct.pack('<HHI',k,layer,len(curves)))
        for curve in curves:
            archive.extend(struct.pack('<I',len(curve)))
            archive.extend(np.rint(curve*8).astype('<i2').tobytes())
        if ledger:
            register(curves,name,k,entries)
    turns=survey(p,record)
    if ledger:
        ledger.mkdir(exist_ok=False)
        for name,fields,rows in [
            ('parts','layer drawing ring side role left top right bottom area knots',entries),
            ('tips','drawing group order side mark x y turn',turns)]:
            with (ledger/(name+'.csv')).open('x',newline='') as f:
                writer=csv.writer(f)
                writer.writerow(fields.split())
                writer.writerows(rows)
        with (ledger/'exposures.csv').open('x',newline='') as f:
            writer=csv.writer(f)
            writer.writerow(['drawing','pose','skull','owl','feathers','marks'])
            for k in p:
                skull = key(k) if k<=3331 else (k if k in FLIGHT else
                        (6701-k if 3361<=k<=3366 else ''))
                bird = 3333 if k<=3340 else 3341 if k==3341 else key(max(3367,k))
                writer.writerow([k,key(k),skull,bird if 3333<=k<=3342 or k>=3357 else '',
                                 k if 3342<=k<=3370 else '',
                                 (3387 if (k-3387)%4<2 else 3390) if k>=3387 else k if 3336<=k<=3340 else (3277 if (k-3277)%4<2 else 3287) if 3277<=k<3293 else ''])
    value=14695981039346656037
    for byte in archive:
        value=((value^byte)*1099511628211)&0xffffffffffffffff
    print(f'{len(archive)} bytes, FNV {value:016x}, SHA-256 {hashlib.sha256(archive).hexdigest()}')
    with output.open('xb') as dest:
        dest.write(archive)


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('packet',type=Path)
    args.add_argument('output',type=Path)
    args.add_argument('--inventory',type=Path)
    opts=args.parse_args()
    make(opts.packet,opts.output,opts.inventory)
