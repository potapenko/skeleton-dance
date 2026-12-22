"""Bind measured curves to the performance. All units are camera pixels."""
import numpy as np


def nearest(points, a, b):
    axis = b-a
    along = np.clip((points-a) @ axis / max(1., axis @ axis), 0., 1.)
    foot = a + np.outer(along, axis)
    return np.linalg.norm(points-foot, axis=1), along


def collapse(points, pose, other):
    """Drive the arch from both ends without moving the planted support."""
    before, after = pose.braces, other.braces
    # Put two stronger pins in the face. Do not drag a grounded fingertip
    # down when the crown hits. The upper half turns with the back.
    site = np.vstack((before, pose.partner, pose.partner+[12.,29.]))
    dest = np.vstack((after, other.partner, other.partner+[12.,29.]))
    distances = np.sum((points[:,None]-site[None])**2, axis=2)
    weights = (distances+10.)**-1.45
    weights[:,8:] *= np.where(points[:,0:1]>=427, 15, .5)
    displacement = (weights @ (dest-site))/weights.sum(1,keepdims=True)
    # The two rear supports are not part of the yielding front pair.
    hind = (points[:,0]<310) & (points[:,1]>230)
    displacement[hind] = (after[0]-before[0])*np.clip((309-points[hind,1:2])/79,0,1)
    loaded = (points[:,1]>303) & (points[:,0]>372) & (points[:,0]<428)
    displacement[loaded] *= np.clip((312-points[loaded,1:2])/9,0,1)
    return displacement


def arms(pose):
    a = pose.guides
    return a[:5], np.vstack((pose.head + [18., 29.], a[5:]))


def attachment(points, chain):
    return np.array([nearest(points, a, b)[0] for a, b in zip(chain, chain[1:])])


def identify(points, pose):
    """Assign one depth to a connected surface, including all its apertures."""
    x, y = points.T
    centre = np.mean(points, axis=0)
    near, far = arms(pose)
    d = attachment(points, near).min(0)
    e = attachment(points, far).min(0) if far[-1, 0] else d+100
    if y.min() >= 186 and y.max()>206 and x.max()<235 and np.ptp(x)>54:
        return 2
    if y.min()<77 and x.min()<230 and x.max()<270:
        return 3
    if y.min() >= 193 and x.max() < 235 and (y.max() > 229 or np.median(d)>12):
        return 2
    if (x.max() < 274 and y.min() < 151 and
            (np.linalg.norm(centre-pose.head) < 31 and np.max(d)>14 or y.min()<74 and x.min()<242)):
        return 3
    if x.max() <= 237 and y.max() > 138 and np.median(d) > 12:
        return 2 if y.min()>=170 else 4
    if np.median(d) < np.median(e):
        return 6
    return 5


def free_movement(pose, other):
    """Bind neighbouring fingers and the gripped shaft to one movement."""
    def controls(key):
        left = key.knees[0]
        right = key.knees[1]
        neck = key.head+[0., 26.]
        body = np.array([
            key.head+[-20,-15],key.head+[20,-15],neck+[-14,0],neck+[18,0],
            neck+[5,15],key.guides[0],key.hip,key.hip+[-18,6],key.hip+[18,6],
            [161,155], [173,174],left,right,
            key.foot+[134,299],key.foot+[179,299],
            key.foot+[90,303],key.foot+[210,303]])
        anchors = [body]
        strength = [np.array([18,18,12,12,13,6,7,8,8,5,5,14,14,14,14,14,14])]
        for chain,valid in zip(arms(key),(True,pose.guides[-1,0]*other.guides[-1,0]>0)):
            if not valid:
                continue
            root, hinge, grip, head=chain[0],chain[1],chain[-2],chain[-1]
            wrist = chain[-3] if len(chain)==5 else .18*hinge+.82*grip
            for left, right, count, amount in ((root,hinge,5,2.),(hinge,wrist,6,2.),
                                                   (wrist,grip,3,3.),(grip,head,5,4.)):
                anchors.append(np.linspace(left,right,count))
                strength.append(np.full(count, amount))
        return np.vstack(anchors),np.concatenate(strength)
    a,w=controls(pose)
    b,_=controls(other)
    change=b-a
    def solve(points):
        dx=points[:,0,None]-a[None,:,0]
        dy=points[:,1,None]-a[None,:,1]
        d=dx*dx+dy*dy
        alpha=w/(d+240)**1.85
        raw = alpha@change/alpha.sum(1,keepdims=True)
        # A point at the shaft tip binds more tightly than a shaded
        # shoulder. Quiet holds keep their original zero derivatives.
        return raw
    return solve


def write_score(dest, poses):
    """Write little endian path records at 1/48 px. No image or intensity data."""
    import struct

    def words(*values):
        return struct.pack('<'+'H'*len(values), *values)

    def coordinates(data):
        values = np.rint(np.asarray(data)*48) + 32768
        if not (np.all(np.isfinite(values)) and values.min()>=0 and values.max()<=65535):
            raise ValueError('Curve outside the drawing plane')
        return values.astype('<u2').tobytes()

    buf = bytearray(words(27, 1, poses[0].n, poses[-1].n))
    for i, pose in enumerate(poses):
        buf += coordinates([*pose.head, *pose.partner, pose.far_light])
        buf += words(len(pose.curves))
        toward = [free_movement(pose,poses[max(0,i-1)]),free_movement(pose,poses[min(i+1,len(poses)-1)])]
        for layer, hole, vertices in pose.curves:
            buf += words(2*layer + int(hole), len(vertices))
            if layer in (0,1,8):
                incoming = collapse(vertices, pose, poses[max(0, i-1)])
                outgoing = collapse(vertices, pose, poses[min(len(poses)-1, i+1)])
            elif layer==7:
                incoming = outgoing = np.zeros_like(vertices)
            else:
                incoming,outgoing = [fn(vertices) for fn in toward]
            buf += coordinates(np.column_stack((vertices, incoming, outgoing)))
    checksum = 14695981039346656037
    for byte in buf:
        checksum = (checksum ^ byte) * 1099511628211 & ((1 << 64)-1)
    with dest.open('xb') as stream:
        stream.write(buf)
    print('Curve bytes', len(buf), 'edition', f'0x{checksum:016x}ull')
