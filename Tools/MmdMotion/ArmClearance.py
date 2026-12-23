"""Joint-space clearance during retargeting, before secondary motion.

The destination rig has a different arm span, hairstyle and glove thickness.
Keep the source wrist and finger orientations. Rotate the upper and lower arm
in model space to carry the palm clear, with soft temporal support on both
sides of each contact. All lengths below are in metres on the target rig.
"""
import numpy as np


def rotate(r, v):
    return (r @ v[..., None])[..., 0]


def turn(w):
    """Rotation vector to matrix, including zero-angle samples."""
    x, y, z = w.T
    zero = np.zeros_like(x)
    k = np.stack([zero, -z, y, z, zero, -x, -y, x, zero], -1).reshape(-1, 3, 3)
    a = np.linalg.norm(w, axis=-1)[:, None, None] / np.pi
    return np.eye(3) + np.sinc(a)*k + .5*np.sinc(.5*a)**2*(k @ k)


def smooth(x):
    # A symmetric kernel avoids retiming hand gestures.
    p = np.pad(x, ((2, 2), (0, 0), (0, 0)), mode='edge')
    return (p[4:] + p[:-4] + 4*(p[3:-1] + p[1:-3]) + 6*p[2:-2]) / 16.


def hand_plane(free, held, arm):
    """Separating planes for the posed hands, including any held prop.

    Sample support directions on a sphere. Bias toward the side the arm
    approaches from, so a deep overlap exits on the same side it entered.
    Filter normals before computing the final support intervals.
    """
    wrist, offsets, radii = free
    other, points, sizes = held
    relative = wrist-other
    normal = np.zeros_like(wrist)
    target = np.full(len(wrist), -1.)
    close = np.flatnonzero(np.linalg.norm(relative, axis=1) < .38)
    if not len(close):
        return normal, target

    k = np.arange(162)
    y = (k+.5)*2/len(k)-1.
    xz = np.sqrt(1.-y*y)
    a = k*np.pi*(3.-np.sqrt(5.))
    axis = np.array([xz*np.cos(a), y, xz*np.sin(a)])
    # Prefer the exposed, forward side to slipping between face and prop.
    bias = relative-.12*arm+np.array([0.,-.042,.092])
    bias /= np.maximum(np.linalg.norm(bias,axis=1,keepdims=True),1.e-6)
    for ids in np.array_split(close, (len(close)+127)//128):
        lo = (offsets[ids]@axis-radii[:,None]).min(1)
        hi = (points[ids]@axis+sizes[:,None]).max(1)
        margin = lo-hi+(relative[ids]+.043*bias[ids])@axis
        # Blend neighbouring samples of the same surface normal.
        weights = np.exp((margin-margin.max(1,keepdims=True))/.004)
        normal[ids] = weights@axis.T/weights.sum(1,keepdims=True)
    for _ in range(7):
        normal = smooth(normal[:,None])[:,0]
    n = normal[close]
    n /= np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1.e-6)
    normal[close] = n
    lo = (np.einsum('ijk,ik->ij',offsets[close],n)-radii).min(1)
    hi = (np.einsum('ijk,ik->ij',points[close],n)+sizes).max(1)
    target[close] = hi-lo+.003+np.sum(other[close]*n,axis=1)
    return normal, target


def move_wrist(a, b, delta):
    """Damped least-squares IK step for the two unconstrained bone directions."""
    metric = ((a*a+b*b).sum(1)+.003)[:,None,None]*np.eye(3)
    for v in (a,b):
        metric -= v[:,:,None]*v[:,None,:]
    impulse = np.linalg.solve(metric,delta[...,None])[...,0]
    return np.cross(np.stack([a,b],1),impulse[:,None])


class WaistShell:
    """Convex supporting planes of the fitted, asymmetric costume at the waist."""

    def __init__(self, points):
        self.lo,self.hi=points.min(0),points.max(0)
        theta=np.arange(20)*np.pi/10
        ring=np.column_stack((np.cos(theta),np.zeros_like(theta),np.sin(theta)))
        slopes=np.radians([-60.,-30.,0.,30.,60.])
        self.axes=np.vstack([ring*np.cos(a)+[0.,np.sin(a),0.] for a in slopes]+
                            [[0.,-1.,0.],[0.,1.,0.]])
        self.support=(points@self.axes.T).max(0)

    def project(self, samples, radii, transform, shift, distance, gradient, index):
        # Broad phase in the pelvis frame. The same planes work for either
        # hand, cross-body gestures and an attached prop in either hand.
        local=samples@transform.transpose(0,2,1)+shift[:,None]
        reach=radii[:,None]+.012
        frame,point=np.where(np.all((local>self.lo-reach)&(local<self.hi+reach),axis=2))
        if not len(frame):
            return
        # Choose the deepest sphere, then blend neighbouring normals to
        # keep the choice of exit direction continuous around a curved bow.
        sep=local[frame,point]@self.axes.T-self.support
        gap=sep.max(1)-radii[point]
        start=np.r_[0,np.flatnonzero(np.diff(frame))+1]
        worst=np.minimum.reduceat(gap,start)
        ids=np.flatnonzero(gap==np.repeat(worst,np.diff(np.r_[start,len(frame)])))
        ids=ids[np.r_[True,np.diff(frame[ids])!=0]]
        # Use the same unitless gap convention as the head and rib cage.
        scale=.16
        d=1.+(gap[ids]-.003)/scale
        active=(d<1.025)&(d<distance[frame[ids]])
        chosen=ids[active]
        rows=frame[chosen]
        faces=sep[chosen]
        normal=np.exp((faces-faces.max(1,keepdims=True))/.006)@self.axes
        normal/=np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1.e-8)
        gradient[rows]=rotate(transform[rows].transpose(0,2,1),normal)/scale
        distance[rows]=d[active]
        index[rows]=point[chosen]


def clear_arms(world, xyz, parent, props=(), microphone=None, waist=None):
    """Modify only arm swing. The input rotations are bind-relative FK."""
    pos = {'root': np.zeros_like(world['head'][:, 0])}

    def joint(name):
        if name not in pos:
            p = parent[name]
            pos[name] = joint(p) + rotate(world[p], xyz[name] - xyz[p])
        return pos[name]

    # The head envelope includes the loose side locks below the jaw
    # and the hair volume behind either ear.
    head = joint('head')
    basis = world['head']
    inv = basis.swapaxes(-2, -1)
    centers = np.array([[0, .083, .003], [0, .008, .022], [0, -.073, .068],
                        [.108, .044, -.026], [-.108, .044, -.026]])
    radii = np.array([[.132, .135, .14], [.124, .095, .122], [.107, .079, .082],
                      [.071, .092, .089], [.071, .092, .089]])
    # Work in the moving rib cage's frame. Fit the two cups to the target
    # chest joints and include the raised bodice edges and tissue travel.
    spine = 'spine_03'
    torso = joint(spine)
    to_torso = world[spine].swapaxes(-2, -1)
    torso_from_head = to_torso @ basis
    shift = rotate(to_torso, head - torso)
    cups = np.array([xyz['chest_2'+s]-xyz[spine] for s in ('_l', '_r')])
    cups[:, 0] *= .8
    cups[:, 1:] -= [.013, .023]
    chest_centers = np.vstack([cups, [0., .044, -.024]])
    chest_radii = np.array([[.068, .082, .070], [.068, .082, .070], [.109, .127, .082]])
    if waist is not None:
        costume=WaistShell(waist)
        to_hips=world['pelvis'].transpose(0,2,1)
        hips_from_head=to_hips@basis
        hip_shift=rotate(to_hips,head-joint('pelvis'))
    held = None
    for side in sorted(('_l','_r'),key=lambda s: not any(p[0].endswith(s) for p in props)):
        upper, lower, hand = (j+side for j in ('upperarm', 'lowerarm', 'hand'))
        shoulder, elbow, wrist = map(joint, (upper, lower, hand))
        start = rotate(inv, shoulder-head)
        a0, b0 = rotate(inv, elbow-shoulder), rotate(inv, wrist-elbow)
        # Spheres for the cuff, palm, and actual posed phalanges.
        offsets, radius = [np.zeros_like(wrist)], [.041]
        for digit in ('thumb', 'index', 'middle', 'ring', 'pinky'):
            j = [joint(f'{digit}_0{i}'+side) for i in range(1, 4)]
            offsets.extend([.5*(j[0]-wrist), *(x-wrist for x in j),
                            j[2]-wrist+.7*(j[2]-j[1])])
            radius.extend([.028, .018, .014, .013, .012])
        # A rigid attachment participates in the same arm solve as the
        # articulated fingers. Sample its entire span, including both caps.
        for owner, a, b, r in props:
            if owner != hand:
                continue
            count = max(1, int(np.ceil(np.linalg.norm(b-a)/(1.4*r))))
            for point in np.linspace(a, b, count+1):
                offsets.append(rotate(world[hand], point))
                radius.append(r)
        hand_rel = inv[:, None] @ np.stack(offsets, 1)[..., None]
        hand_rel = hand_rel[..., 0]
        # Use tighter contact spheres between hands than around the hair.
        # Include fingertips on the last bone, beyond the final knuckle.
        hand_radii = np.array([.026]+[.017,.012,.010,.009,.009]*5+radius[26:])
        # Samples on the forearm and the free part of the sleeve. The
        # clavicle and the armhole must remain seated at their bind positions.
        u = np.array([.43, .57, .75, 1.])
        v = np.array([.13, .28, .43, .58, .73, .87])
        coeff = np.array([(s, 0.) for s in u] + [(1., s) for s in v] +
                         [(1., 1.)]*len(radius))
        shell = np.array([.031, .038, .044, .044] + [.041]*len(v) + radius)
        # Only the hand and cuff need to clear the dangling ends. An arm
        # raising the cloth from underneath can contact those strands.
        reach = radii[None, :, :] + shell[:, None, None]
        reach[:len(u), 1:] = .001
        reach[:len(u), 0] -= [.009, .021, .009]
        reach[len(u):len(u)+len(v), 2] = .001
        # The collar of the glove flares beyond the forearm. The finger
        # samples follow the articulated hand, even when the fist closes.
        clearance = shell.copy()
        clearance[len(u):len(u)+len(v)] = [.044, .043, .046, .045, .037, .032]
        chest_reach = chest_radii + clearance[:, None, None]
        chest_reach[:2] = .001  # exclude the shoulder seam
        chest_inv2 = 1./chest_reach**2
        da = np.zeros((len(head), 2, 3))
        goal = None
        if microphone is not None and microphone[0] == hand:
            # A singing gesture on a different rig can raise the grille
            # above the eyes. Ease its centre below the lip only while
            # the performer is holding it close to the face. Preserve
            # intentional pull-aways, the original palm roll and grip.
            cap = rotate(inv, rotate(world[hand], microphone[1]))
            mouth = xyz['lipup_m'] - xyz['head']
            relative = start + a0 + b0 + cap - mouth
            near = np.clip((.245 - np.linalg.norm(relative, axis=1)) / .10, 0., 1.)
            blend = near*near*(3.-2.*near)
            for _ in range(10):
                blend = smooth(blend[:,None,None])[:,0,0]
            correction = (np.array([0., -.042, .092])-relative)*[.38,.78,.58]
            goal = a0+b0+blend[:,None]*correction
        if held is not None:
            center = start+a0+b0
            if microphone is not None:
                # In a two-hand gesture the free hand needs to follow
                # the corrected grip, including its displacement from the
                # source. Let the fingertips curl around its outer side.
                anchor, grip, _ = held
                contact = grip[:,[7,12,17,22]].mean(1)
                tip = hand_rel[:,[9,14,19,24]].mean(1)
                near = np.linalg.norm(center+tip-anchor-contact,axis=1)
                t = np.clip((.123-near)/.067,0.,1.)
                t = t*t*(3.-2.*t)
                for _ in range(8):
                    t = smooth(t[:,None,None])[:,0,0]
                side_axis = -1. if side=='_r' else 1.
                approach = np.array([.012*side_axis,.004,.053])
                center += t[:,None]*(anchor+contact+approach-tip-center)
                goal = center-start
            normal, limit = hand_plane((center,hand_rel,hand_radii),held,b0)
        if goal is not None:
            for _ in range(5):
                a = rotate(turn(da[:,0]),a0)
                b = rotate(turn(da[:,1]),b0)
                da += move_wrist(a,b,goal-a-b)
                da = smooth(da)
        frames = np.arange(len(head))
        for it in range(32):
            a = rotate(turn(da[:, 0]), a0)
            b = rotate(turn(da[:, 1]), b0)
            p = start[:, None] + coeff[None, :, 0:1]*a[:, None] + coeff[None, :, 1:2]*b[:, None]
            p[:, -len(radius):] += hand_rel
            # Project the most penetrating point onto its ellipsoid.
            vec = p[:, :, None]-centers
            dist2 = np.einsum('ijkl,ijkl->ijk', vec, vec/(reach*reach))
            point, patch = np.unravel_index(dist2.reshape(len(head), -1).argmin(1), dist2.shape[1:])
            k = (frames, point, patch)
            d = np.sqrt(dist2[k])
            g = vec[k]/reach[point, patch]**2/np.maximum(d[:, None], 1e-5)
            # Solve head and torso contacts together. All rotations stay in
            # joint space, so correcting the wrist cannot lengthen the arm.
            body = p @ torso_from_head.transpose(0, 2, 1) + shift[:, None, :]
            offset = body[:, :, None] - chest_centers
            dist = np.einsum('ijkt,jkt,ijkt->ijk', offset, chest_inv2, offset)
            tip, region = np.unravel_index(dist.reshape(len(head), -1).argmin(1), dist.shape[1:])
            best = np.sqrt(dist[frames, tip, region])
            active = (best < d) & (best < 1.025)
            local = (offset[frames, tip, region] * chest_inv2[tip, region] /
                     np.maximum(best[:, None], 1e-5))
            g[active] = rotate(torso_from_head.transpose(0, 2, 1), local)[active]
            d[active], point[active] = best[active], tip[active]
            if waist is not None:
                costume.project(p,clearance,hips_from_head,hip_shift,d,g,point)
            jac = np.cross(np.stack([a, b], 1), g[:, None])*coeff[point, :, None]
            scale = np.minimum(.24, np.maximum(0., 1.025-d) / (.02 + (jac*jac).sum((1, 2))))
            da += scale[:, None, None]*jac
            if held is not None:
                depth = np.maximum(0.,limit-np.sum((start+a+b)*normal,axis=1))
                active = depth>0
                da[active] += move_wrist(a[active],b[active],depth[active,None]*normal[active])
            da = smooth(da)*.993
        if held is None:
            anchor = start + rotate(turn(da[:,0]),a0) + rotate(turn(da[:,1]),b0)
            # Include the sleeve in the held side's separating plane. A free
            # fingertip can clear the hand while crossing the other cuff.
            fore = rotate(turn(da[:,1]),b0)
            span = np.array([.12,.23,.34,.46,.58,.71,.86])
            sleeve = -fore[:,None]*span[:,None]
            held = (anchor,np.concatenate((hand_rel,sleeve),axis=1),
                    np.r_[hand_radii,.029,.032,.037,.04,.041,.04,.037])
        for i, name in enumerate((upper, lower)):
            world[name] = basis @ turn(da[:, i]) @ inv @ world[name]
