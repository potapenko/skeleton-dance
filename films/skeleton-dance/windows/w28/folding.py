"""Follow the low fingers and the two planted feet after the first buckle."""
import numpy as np

from support import stroke


def step(n, keys):
    a,b = np.asarray(keys).T
    return float(np.interp(n,a,b))


def joint(image, x0, y0):
    """Locate the ink between the toes and the last tarsal."""
    col = np.arange(round(x0)-3,round(x0)+4)
    shade = image[y0-2:y0+4,col].mean(0)
    return col[np.argmin(shade+4.*abs(col-x0))]+.5


def divide(image, x1, x2, middle):
    """Read the three ridges together. Their widths vary independently."""
    profile = image[:,round(x1):round(x2)].mean(1)
    best = []
    for j in range(middle-2,middle+3):
        for i in range(j-5,j-2):
            for k in range(j+3,j+6):
                top = profile[i+1:j].min()
                bottom = profile[j+1:k].min()
                ink = top+bottom+profile[i-2]+profile[k+3]
                light = profile[i]+profile[j]+profile[k]
                score = light-.72*ink-9*abs(j-middle)-6*abs((k-i)-8)
                best.append((score,(i,j,k)))
    heights = []
    for peak in max(best)[1]:
        left,centre,right = profile[peak-1:peak+2]
        offset = .5*(right-left)/max(28.,2*centre-right-left)
        heights.append(peak+float(np.clip(offset,-.32,.32)))
    return heights


def foot(n, image, paper, left):
    # The first foot slides out under the club throw, farther to the
    # left during the lift, and back a little as the weight leaves it.
    if left:
        root = step(n,[(7050,103),(7051,96),(7052,96),(7053,94),(7054,91),
                       (7071,91),(7072,86),(7073,82),(7074,77),(7075,75),
                       (7076,73),(7077,71),(7078,67),(7079,64),(7085,64),
                       (7086,69),(7088,76),(7091,76),(7093,73)])
        edge = joint(image,root,299)
        width = step(n,[(7050,24),(7051,27),(7052,36),(7054,40),(7071,39),
                        (7073,39),(7076,37),(7078,36),(7079,39),(7085,39),
                        (7088,36),(7093,33)])
        tips = (6,0,1) if n <= 7051 else (13,0,5) if n <= 7073 else (5,0,2)
        near,far = edge-width, edge
        read = max(near+max(tips),edge-17),edge-4
        if 7051<=n<=7073:
            read = edge-16,edge-4
        middle = 297 if n <= 7050 else 298
    else:
        # The descending shaft and the upturned other leg hide the tips
        # around the final strike. Keep the exposed short sections only.
        if 7039 <= n <= 7042:
            return []
        root = step(n,[(7050,204),(7051,200),(7052,198),(7053,194),(7054,190)])
        edge = joint(image,root,302)
        near,far = edge,step(n,[(7038,223),(7043,220),(7051,220),(7054,222),(7072,224)])
        tips = (1,0,1) if n < 7052 else (6,0,1)
        read = edge+4, min(edge+16,far-4)
        middle = 302
    peaks = divide(image,*read,middle)
    if not left and n>=7052:
        # The tip of the top toe ends well before the middle one. Their
        # crests lean away from each other at the half-covered joint.
        y = np.clip(peaks[1],301.15,303.35)
        peaks = [y-np.clip(peaks[1]-peaks[0],3.66,4.12), y,
                 y+np.clip(peaks[2]-peaks[1],4.21,4.94)]
    # Do not allow a broad interior selection to bridge across a fine
    # separator. Each toe gets one return. The top one recedes first.
    if left:
        paper[290:309,int(near)-2:round(far)] = False
    else:
        paper[297:311,round(near):round(far)+1] = False
    curves = []
    for i,y in enumerate(peaks):
        start,stop = (near+tips[i],far) if left else (near,far-tips[i])
        upper = min((1.19,1.38,1.88)[i], (y-peaks[i-1]-1.55)*.5 if i else 1.39)
        lower = min((1.44,1.42,2.08)[i], (peaks[i+1]-y-1.55)*.5 if i<2 else 2.08)
        # Both rows turn slightly towards the ground at the right.
        fall = (.61,.48,.49)[i] if n<7052 else (1.03,.86,.56)[i]
        if not left and n>=7052:
            fall = (.31,.87,.73)[i]
            upper = (1.19,1.01,1.52)[i]
            lower = (.95,1.17,2.18)[i]
        if left and 7051<=n<=7073 and i==0:
            # The turning metatarsal partly hides the back toe.
            upper *= .74
            lower *= .76
        path = stroke(start,stop,y-.45*fall,upper,lower,fall)
        if n>=7052:
            path[[3,9],1] -= .43 if left else (.56,.18,.27)[i]
            if left:
                path[:3,1] += (1.35 if n<=7073 else .83)
                path[10:,1] += (1.35 if n<=7073 else .83)
        if n>=7093 and left and i==1:
            # The middle sliver narrows into the root in the held pose.
            path[4:9,1] += (.44,.4,.04,-.34,-.34)
        curves.append(path)
    return curves


def spreading(image, paper):
    # The open jaw frees a low hand. Three fingers turn to the right.
    # The lowest divides again at the distal joint and hooks downward.
    profile = image[:,419:430].mean(1)
    c = 332+int(np.argmax(profile[332:336]))
    b = c-4+int(np.argmax(profile[c-4:c-2]))
    a = b-4+int(np.argmax(profile[b-4:b-2]))
    paper[325:c+10,416:440] = False
    paper[328:c+10,440:456] = False
    paths = [stroke(416,438,a,.99,.87,-.83),
             stroke(416,454,b,.87,.91,.38),
             stroke(433,450,c-.93,.89,.94,.96)]
    bend = np.array([(416,c-.48), (423,c-.69),(429,c-.37),(431,c-.77),
                     (434,c+2.27),(436,c+3.9),(441,c+5.85),(441,c+6.62),
                     (437,c+6.87),(434,c+5.91),(430,c+2.08),(419,c+2.06),
                     (416,c+1.55)],'f')
    paths.append(bend)
    return paths


def resting_hand(image, paper):
    # One long finger crosses the two behind it. Their light is cut in
    # two by its bend. The return below the cuff lies outside the crop.
    finger = image[:,362:372].mean(1)
    y = 337+int(np.argmax(finger[337:341]))
    low = 342+int(np.argmax(finger[342:346]))
    wrist = 342+int(np.argmax(image[342:346,380:389].mean(1)))
    start = y+.5
    stop = wrist+.5
    paper[336:347,356:397] = False
    upper = np.array([(359,start+.12),(363,start-.94),(371,start-1.86),
                      (373,start-1.29),(378,stop-2.1),(387,stop-1.24),
                      (397,stop-.84),(397,stop+1.1),(390,stop+1.55),
                      (381,stop+1.1),(376,stop-.41),(371,start+1.34),
                      (367,start+1.01),(361,start+1.25)],'f')
    return [upper,stroke(358.4,372.3,low,.91,.96,.2),
            stroke(381,397,wrist-3.35,.83,.81,.72)]


def lower_foot(n, image, paper):
    # The nearer shin passes over the far foot on the second bend.
    # Only the unobstructed part of each row is visible beyond it.
    paths = []
    height = 325 if n<7028 else 329 if n<7033 else 335
    for l,r,k in [(282,317,height)] + (
            [(272 if n<7028 else 277,296,307)] if n<7033 else []):
        ys = divide(image,l+4,r-5,k)
        near = k>320
        if near:
            # Damp the excursion of the faintest toe using its own ankle.
            # Dull turf below the foot has a similar value to the paper.
            rows = np.arange(height-7,height+8)
            light = np.maximum(0.,image[rows,l-6:l-2].mean(1)-115.)
            centre = np.average(rows,weights=light+.5)+.84
            target = np.clip(ys[1],centre-.7,centre+.7)
        else:
            target = np.clip(ys[1],305.45,307.85)
        ys = [target-np.clip(ys[1]-ys[0],3.9,4.46),target,
              target+np.clip(ys[2]-ys[1],4.22,4.91)]
        paper[k-8:k+10,l:r+2] = False
        for i,v in enumerate(ys):
            start = l+(0 if near else .35)
            tilt = (1.77,2.07,1.95)[i] if near else (.83,1.07,.76)[i]
            high = (1.04,.97,1.37)[i]
            low = (.89,1.13,1.51)[i]
            path = stroke(start,r-(5,0,.72)[i],v-tilt*.38,high,low,tilt)
            path[[3,9],1] -= .39
            paths.append(path)
    return paths


def restore_turn(n, image, paper, response):
    # From here the folded arm changes sides. Read only the slivers
    # enclosed by the near wrist and its distal return. Grass is lighter
    # than several of the finger interiors outside these apertures.
    if n<=7032:
        windows = [(424,328,458,345,102), (419,345,438,353,96)]
    elif n<=7038:
        windows = [(381,330,407,335,124), (379,337,408,342,123),
                   (406,338,424,354,117)]
    else:
        return
    for l,t,r,b,threshold in windows:
        area = np.s_[t:b,l:r]
        level = image[area].astype('f')
        light = level-threshold
        response[area] = np.maximum(response[area],light)
        paper[area] |= light>0


def supports(n, image, paper, response):
    # At impact the player is already held independently on the final
    # pose. Leave the flying ends in front of his right foot untouched.
    if 7093<=n<=7096:
        return {}
    result = {'player': foot(n,image,paper,True)+foot(n,image,paper,False)}
    if n<=7027:
        result['partner'] = spreading(image,paper)
    elif 7040<=n<=7071:
        result['partner'] = resting_hand(image,paper)
    elif 7073<=n<=7076:
        result['partner'] = hanging(image,paper,n)
    else:
        restore_turn(n,image,paper,response)
    if 7075<=n<=7077:
        between_arms(n,paper)
    if n==7078:
        # The low forearm now passes through the reflection on the trunk.
        # Follow the local ink up to the crossing in front of the shoulder.
        for x in range(76,114):
            middle = round(82.+.18*(x-78))
            strip = np.s_[middle-4:middle+5,x]
            level = image[strip].astype('f')-151.
            paper[strip] |= level>0
            response[strip] = np.maximum(response[strip],level)
    if n<=7038:
        result.setdefault('partner',[]).extend(lower_foot(n,image,paper))
    if 7052<=n<=7071:
        # As the right ankle hinges, the small triangle between the shin
        # and the other dancer's heel exposes pale turf, bounded by ink.
        for y in range(279,297):
            x = 207-(y-279)
            paper[y,x:217] &= image[y,x:217] > (119 if n in (7062,7063) else 155)
    if n in (7053,7064,7065):
        # On these three swings the sloping outside of the pen also
        # carries a reflection. Stop at the dark edge of the nearer leg.
        area = np.s_[253:297,158:223]
        paper[area] &= image[area] > 158
    return result


def ridge(image, guide, width, across=False):
    """Find the crest of a finger between two dark pen edges.

    The guide gives the bearing and attachment through a crossing. Each
    station searches across the stroke, then uses the two shoulders of the
    light to locate its centre between the negative's camera samples.
    """
    scan = image.T if across else image
    stops,pins = np.asarray(guide).T
    axis = np.arange(stops[0],stops[-1]+1)
    bearing = np.interp(axis,stops,pins)
    centres = []
    for row,x in zip(axis,bearing):
        line = scan[row].astype('f')
        cols = np.arange(round(x)-1,round(x)+2)
        edges = np.maximum(line[cols-2],line[cols+2])
        score = line[cols]-.41*edges-31.*np.square(cols-x)
        k = int(cols[np.argmax(score)])
        a,b,c = line[k-1:k+2]
        part = np.clip(.5*(c-a)/max(30.,2*b-a-c),-.42,.42)
        centres.append(.73*(k+part)+.27*x)
    centre = np.convolve(np.pad(centres,2,mode='edge'),[.09,.24,.34,.24,.09],mode='valid')
    count = max(4,round(len(axis)/3))
    pick = np.rint(np.linspace(0,len(axis)-1,count)).astype('i4')
    s = axis[pick]+.5
    u = centre[pick]+.5
    r = width*np.interp(s,[s[0],s[1],s[-2],s[-1]],[.67,1.,1.,.53])
    exterior = np.column_stack((u-r,s))
    interior = np.column_stack((u+r,s))
    points = np.vstack(([u[0],s[0]-.52], exterior, [u[-1],s[-1]+.54], interior[::-1]))
    return (points[:,::-1] if across else points).astype('f')


def hanging(image, paper, n):
    # At first the two hands are in profile. Two short ends show on the
    # far side of the nearer wrist. On the next drawing two long fingers
    # point down and left, one behind them turns out above the tips.
    if n == 7073:
        paper[281:290,382:398] = False
        paper[332:340,371:398] = False
        return [ridge(image,[(384,284),(391,285),(397,287)],.94,True),
                ridge(image,[(375,333),(384,336),(398,339)],1.06,True)]
    if n == 7074:
        paper[290:328,354:396] = False
        paper[284:290,390:410] = False
        return [ridge(image,[(290,381),(299,378),(307,376),(318,367),(325,359)],1.11),
                ridge(image,[(290,385),(302,383),(312,377),(325,366)],1.19),
                ridge(image,[(359,300),(370,295),(377,289)],1.09,True),
                ridge(image,[(389,284),(396,286),(405,287)],1.14,True)]
    # Separate the hanging fingers on the first two vertical poses.
    # Fingertips disappear behind each other at unequal heights.
    if n == 7075:
        paper[253:303,329:352] = False
        paper[247:299,353:371] = False
        guides = [
            ([(254,336),(269,333),(280,332)],.88),
            ([(253,340),(270,336),(283,335),(293,335)],1.19),
            ([(253,344),(268,341),(286,339),(300,337)],1.47),
            ([(253,348),(267,349),(278,348)],1.53),
            ([(247,357),(261,356),(272,354)],1.07),
            ([(248,361),(266,360),(293,358)],1.39),
            ([(247,364),(264,364),(286,362)],1.12),
            ([(247,367),(257,368),(275,367),(281,365)],.93)]
    else:
        # A strip of grass shines between two dark wrists. It has no
        # joint at either end. Preserve the opening as the hands part.
        for y in range(162,207):
            u = round(327.-(y-164)*.074)
            paper[y,u:334] &= image[y,u:334]>161
        paper[219:262,303:326] = False
        paper[219:263,329:346] = False
        guides = [
            ([(219,311),(233,307),(242,307),(250,308)],1.06),
            ([(219,315),(231,311),(243,310),(254,310)],1.03),
            ([(219,320),(230,316),(244,313),(259,313)],1.58),
            ([(219,324),(233,322),(247,320),(251,318)],1.18),
            ([(219,332),(227,332),(234,332)],.94),
            ([(219,337),(230,336),(241,335),(257,334)],1.58),
            ([(219,340),(233,339),(248,338),(259,336)],1.08),
            ([(220,343),(232,343),(244,342),(253,340)],1.05)]
    return [ridge(image,line,width) for line,width in guides]


def between_arms(n, paper):
    # At these three stages a pale tongue of lawn enters the narrow
    # opening between the forearms. It stops short of either joint.
    from cv2 import connectedComponentsWithStats
    l,t,r,b = {7075:(350,152,360,253),7076:(325,160,334,205),
               7077:(298,143,308,200)}[n]
    count, labels, bounds, _ = connectedComponentsWithStats(paper.astype('u1'),connectivity=4)
    for i in range(1,count):
        x,y,w,h,_ = bounds[i]
        if l<=x and t<=y and x+w<=r and y+h<=b:
            paper[labels==i] = False
