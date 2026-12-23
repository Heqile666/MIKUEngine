"""Bake the body from a PMD dance to the Cinderella rig. Requires Python 3 and NumPy.

Run at the repository root. Keep derived local dance assets beside the study map.
The VMD source and music are never changed. Camera tracks are omitted.
"""
import argparse
import base64
import collections
import json
import struct
from pathlib import Path

import numpy as np


def unit(x):
    return x / np.maximum(1e-12, np.linalg.norm(x, axis=-1, keepdims=True))


def tr(x):
    return x.swapaxes(-1,-2)


def apply(r,v):
    return (r @ np.asarray(v)[...,None])[...,0]


def matrix(q):
    x,y,z,w=unit(q).T
    return np.stack([1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),
                     2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),
                     2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)],-1).reshape(-1,3,3)


def quat(m):
    # Select the largest quaternion component to handle half turns.
    x,y,z=m[:,0,0],m[:,1,1],m[:,2,2]
    a,b,c=m[:,0,1]+m[:,1,0],m[:,0,2]+m[:,2,0],m[:,1,2]+m[:,2,1]
    u,v,w=m[:,2,1]-m[:,1,2],m[:,0,2]-m[:,2,0],m[:,1,0]-m[:,0,1]
    rows=np.array([[1+x-y-z,a,b,u],[a,1+y-x-z,c,v],
                   [b,c,1+z-x-y,w],[u,v,w,1+x+y+z]]).transpose(2,0,1)
    q=unit(rows[np.arange(len(m)),np.diagonal(rows,axis1=1,axis2=2).argmax(axis=1)])
    signs=np.where((q[1:]*q[:-1]).sum(-1)<0,-1.,1.).cumprod()
    q[1:]*=signs[:,None]
    return q


def slerp(a,b,t):
    dot=np.sum(a*b,axis=-1,keepdims=True)
    b=np.where(dot<0,-b,b)
    h=np.arccos(np.clip(abs(dot),0,.99999999))
    return unit(a*np.sin((1-t)*h)+b*np.sin(t*h))


def basis(v,side):
    u=unit(v)
    n=unit(np.cross(u,side))
    return np.stack((u,np.cross(n,u),n),axis=-1)


def curves(t,data):
    a,b,c,d=data.transpose(1,0,2)/127.
    def cubic(s,m,n):
        return s*(3*(1-s)**2*m+3*(1-s)*s*n+s*s)
    lo,hi=0.,1.
    for _ in range(16):
        mid=.5*(lo+hi)
        mask=cubic(mid,a,c)<t
        lo,hi=np.where(mask,mid,lo),np.where(mask,hi,mid)
    return np.where(t<=0,0,np.where(t>=1,1,cubic(.5*(lo+hi),b,d)))


def motion_file(directory, motion_path):
    return directory/'Motion.vmd' if motion_path is None else motion_path


def bone_aliases(bones, keys):
    # Match CP932 bytes first. A VMD name truncated at byte 15 may not decode.
    # Fold digits only, and only between unambiguous, otherwise unmatched names.
    digits = str.maketrans('０１２３４５６７８９', '0123456789')
    def by_digits(names):
        groups = collections.defaultdict(list)
        for raw in names:
            try:
                key = raw.decode('cp932').translate(digits)
            except UnicodeDecodeError:
                continue
            groups[key].append(raw)
        return groups

    names = [b['name'].encode('cp932', errors='replace')[:15] for b in bones]
    existing = set(names)
    targets = by_digits(names)
    aliases = {}
    for key, tracks in by_digits(keys).items():
        matches = targets.get(key, [])
        if len(tracks) == len(matches) == 1 and tracks[0] not in existing:
            aliases[matches[0]] = tracks[0]
    return aliases


def source(directory,times,motion_path=None):
    bones=json.loads((directory/'Character/Skeleton/Bones.json').read_text(encoding='utf8'))['bones']
    file=motion_file(directory,motion_path)
    vmd=file.read_bytes()
    if len(vmd)<54 or not vmd.startswith(b'Vocaloid Motion Data 0002'):
        raise ValueError(f'Expected a VMD 0002 motion: {file}')
    keys=collections.defaultdict(dict)
    record=struct.Struct('<15sI7f64s')
    count,=struct.unpack_from('<I',vmd,50)
    if not count or 54+count*record.size>len(vmd):
        raise ValueError(f'Missing or incomplete VMD bone tracks: {file}')
    for name,f,*data in record.iter_unpack(vmd[54:54+count*record.size]):
        keys[name.split(b'\0')[0]][f]=data
    aliases=bone_aliases(bones,keys)
    base={};pos={};rot={}
    for joint in bones:
        name=joint['name']
        base[name]=np.array(joint['pos'])*[1.,1.,-1.]
    def sample(i):
        joint=bones[i]
        name=joint['name']
        if name in pos:return
        raw=name.encode('cp932',errors='replace')[:15]
        values=keys.get(aliases.get(raw,raw),{})
        if len(values)>1:
            frames=np.array(sorted(values))
            hi=np.clip(frames.searchsorted(times),1,len(frames)-1)
            lo=hi-1
            t=np.clip((times-frames[lo])/(frames[hi]-frames[lo]),0,1)
            q=np.array([values[f][:7] for f in frames])
            ctrl=np.array([list(values[f][7][:16]) for f in frames],float).reshape(-1,4,4)
            k=curves(t[:,None],ctrl[hi])
            offset=q[lo,:3]+k[:,:3]*(q[hi,:3]-q[lo,:3])
            r=slerp(unit(q[lo,3:]),unit(q[hi,3:]),k[:,3:])
        else:
            q=next(iter(values.values()),[0,0,0,0,0,0,1])
            offset=np.tile(q[:3],(len(times),1))
            r=np.tile(q[3:7],(len(times),1))
        offset=offset*[1.,1.,-1.]
        local=matrix(r*[-1.,-1.,1.,1.])
        p=joint['parent_index']
        if p<0:
            pos[name]=offset+base[name];rot[name]=local
        else:
            sample(p)
            parent=bones[p]['name']
            pos[name]=pos[parent]+apply(rot[parent],base[name]-base[parent]+offset)
            rot[name]=rot[parent]@local
    for i,b in enumerate(bones):
        if b['name'] in ('上半身','上半身２','下半身','首','頭','両目') or b['name'].startswith(('左','右')):
            sample(i)
    return base,pos,rot


def morph_curves(file,frames):
    # VMD morph keys use linear interpolation, independent of bone Beziers.
    data=file.read_bytes()
    at=54+111*struct.unpack_from('<I',data,50)[0]
    count,=struct.unpack_from('<I',data,at)
    record=struct.Struct('<15sIf')
    if at+4+record.size*count>len(data):
        raise ValueError('Incomplete VMD morph section')
    channels=collections.defaultdict(dict)
    for raw,f,w in record.iter_unpack(data[at+4:at+4+record.size*count]):
        name=raw.split(b'\0')[0].decode('cp932',errors='replace')
        if not np.isfinite(w):
            raise ValueError('Invalid morph weight in '+name)
        channels[name][f]=w
    values=collections.defaultdict(lambda:np.zeros_like(frames))
    for name,keys in channels.items():
        samples=sorted(keys)
        values[name]=np.clip(np.interp(frames,samples,[keys[f] for f in samples]),0,1)
    return values


def facial_poses(file):
    """Decode the rig's packed local transforms, including reduced keys."""
    clip=json.loads(file.read_bytes())
    if clip['version']!=3 or clip['skeleton']!='Characters/Cinderella/Client/Default/Cinderella.skeleton':
        raise ValueError('Expected a Cinderella library animation: '+str(file))
    result={}
    for track in clip['tracks']:
        mask=track['channels']
        fmt='<H'+('3f' if mask&1 else '')+('4h' if mask&2 else '')+('3f' if mask&4 else '')
        rows=np.array(list(struct.iter_unpack(fmt,base64.b64decode(track['samples']))),float)
        values=np.tile([0.,0.,0.,0.,0.,0.,1.],(len(rows),1))
        if mask&1:
            values[:,:3]=rows[:,1:4]
        if mask&2:
            skip=4 if mask&1 else 1
            values[:,3:]=unit(rows[:,skip:skip+4])
        samples=np.arange(clip['frameCount'])
        pose=np.column_stack([np.interp(samples,rows[:,0],v) for v in values.T])
        pose[:,3:]=unit(pose[:,3:])
        result[track['bone']]=pose
    return result


def face_tracks(content,directory,frames,rest,rotations,motion_path=None,head_rotation=None):
    m=morph_curves(motion_file(directory,motion_path),frames)
    library=content/'Characters/Cinderella/Animations/Library'
    lips=facial_poses(library/'Explore/SpecialMove/AN_Ashley_N_SM_WindowHookLanding.anim')
    blink=facial_poses(library/'Story/Facial/AN_Plot_Ashley_EA_Natural_Blink.anim')
    # Find poses by articulation. No timings from these library clips enter
    # the dance. Local +Z points down on Cinderella's lip and lid controls.
    opened=np.argmax(lips['lipdown_m'][:,2]-lips['lipup_m'][:,2])
    wide=np.argmax(lips['angulusoris_l'][:,0]-lips['angulusoris_r'][:,0])
    closed=np.argmax(np.linalg.norm(blink['eyeBall_l'][:,3:6],axis=1))
    identity=np.tile([0.,0.,0.,1.],(len(frames),1))
    zero=np.zeros((len(frames),3))
    tracks=[]
    def emit(name,t=zero,q=identity):
        if name not in rest:
            raise ValueError('Missing facial joint '+name)
        if np.max(abs(t))<1e-7 and np.max(abs(q[:,:3]))<1e-7:
            return
        keys=[dict(time=i/60,translation=p.tolist(),rotation=r.tolist())
              for i,(p,r) in enumerate(zip(t.round(7),unit(q).round(7)))]
        tracks.append(dict(bone=name,keys=keys))

    # Preserve the VMD phoneme timing, including partial vowels. The
    # reference mouth has a 1.9 mm gap and corner weights below 0.5.
    # Work from a closed rest rather than adding open vowels to that gap.
    vowels=np.column_stack([m[v] for v in 'あいうえお'])
    vowels/=np.maximum(1.,vowels.sum(axis=1,keepdims=True))
    opening,spread,rounding=(vowels@np.array([
        [1.00, .26, .00], [.26,1.06, .00], [.42,-1.07,1.00],
        [ .68, .79, .00], [.78,-1.04, .86]])).T
    opening=np.maximum(opening,.94*m['ワ'])
    # A smiling blink and a regular blink have different eyelid arcs.
    # Carry the expression into the cheeks and mouth without replacing
    # vowel widths, or giving every closed eye a smile.
    wink=np.maximum(m['ウィンク'],m['ウィンク右'])
    smile=np.maximum.reduce([m['にこり'],m['にやり'],m['ワ'],m['笑い'],.68*wink])
    smile=np.maximum(smile,ease_samples(smile[:,None],12)[:,0])
    tense=np.maximum(m['怒り'],m['真面目'])
    worry=m['困る']
    jaw=opening*1.36
    for name in ('lipup_m','lipdown_m','upperteeth','lowerteeth'):
        t=jaw[:,None]*lips[name][opened,:3]
        # Open more below the lip line. Keep the front teeth behind the
        # inner rim, particularly while the upper and lower lip meet.
        t[:,2]+=.0011*opening
        if name.startswith('lip'):
            t[:,2]+=(.00085 if name=='lipup_m' else -.00092)*(1.-opening)
            t[:,1]+=.0019*rounding+.00028*(1.-opening)
        else:
            t[:,1]-=.00145 if name=='upperteeth' else .00220
            # At rest the two dental meshes overlap. Keep their minimum
            # opening independent from the lip seal, then release as the
            # two rows separate by the first millimetre of articulation.
            gap=.00050*np.clip(1.-10.88*opening,0.,1.)
            t[:,2]+=(-1 if name=='upperteeth' else 1)*(.00045+gap)
        emit(name,t)
    for side in ('l','r'):
        name='angulusoris_'+side
        t=opening[:,None]*lips[name][opened,:3]
        extent=lips[name][wide,:3]
        t[:,0]+=np.clip(spread+.36*smile,-1.4,1.35)*extent[0]
        t[:,1]+=rounding*.0014
        t[:,2]-=.0012+.0068*smile+.0018*spread-.0024*worry-.0018*tense+.0013*rounding
        t[:,2]-=.0020*m['ワ']
        t[:,2]=np.clip(t[:,2],-.011,.0035)
        emit(name,t)
    for name,amount in [('jaw_01',.55),('tongue_01',.67)]:
        displacement=rest['lowerteeth'][:3,:3]@lips['lowerteeth'][opened,:3]
        emit(name,(jaw*amount)[:,None]*(rest[name][:3,:3].T@displacement))

    gaze=identity
    if '両目' in rotations:
        # Keep the authored line of sight when redistributing head motion.
        # Swing the irises towards the target without applying an axial
        # roll to them, particularly while the head tilts side to side.
        relative=tr(rotations['頭'] if head_rotation is None else head_rotation)@rotations['両目']
        direction=relative[:,:,2]
        gaze=unit(np.column_stack((-direction[:,1],direction[:,0],np.zeros(len(frames)),
                                   1.+direction[:,2])))
        # Compress large gaze excursions to keep the shallow iris mesh
        # behind the lids. Apply one common target in the head frame.
        gaze[:,:2]=np.array([.051,.082])*np.tanh(gaze[:,:2]/[.050,.074])
        gaze[:,2]=0.
        gaze=unit(gaze)
    for side,jp,wink in [('l','左','ウィンク'),('r','右','ウィンク右')]:
        close=np.maximum(m['まばたき'],m[wink])
        happy=np.maximum(m['笑い'],m['ウィンク２' if side=='l' else 'ｳｨﾝｸ２右'])
        happy=happy+.88*happy**2*(1.-happy)
        closure=1-(1-close)*(1-happy)*(1-m['細目'])
        lifted=happy+.34*m[wink]*(1.-happy)
        suffix='_'+side
        eye='eyeBall'+suffix
        bind=rest[eye][:3,:3]
        direction=quat(bind.T@matrix(gaze)@bind)
        blink_eye=np.tile(blink[eye][closed,3:],(len(frames),1))
        emit(eye,q=slerp(direction,slerp(identity,blink_eye,.40),closure[:,None]))
        # The library blink supplies lid roll and corner motion. The mesh
        # lacks the complementary lid morph, so close the gap using the
        # bound control spacing and the measured skin-weight falloff.
        upper,lower='upeyelid'+suffix,'loweyelid'+suffix
        span=np.linalg.norm(rest[upper][:3,3]-rest[lower][:3,3])
        for name in (upper,lower,'insideeye'+suffix,'outsideeye'+suffix):
            t=zero.copy()
            q=identity
            if name in blink:
                sample=blink[name][closed]
                t=closure[:,None]*sample[:3]
                q=slerp(identity,np.tile(sample[3:],(len(frames),1)),closure[:,None])
            if name==upper:
                t[:,2]+=span*(.52*closure-.045*m['びっくり']-.18*lifted)
                t[:,1]+=.00065*closure
            elif name==lower:
                t[:,2]-=span*(.185*closure+.215*lifted+.050*happy*(1-closure))
                t[:,1]+=.0013*closure+.0009*lifted
            elif name=='outsideeye'+suffix:
                t[:,2]+=.0018*lifted
            emit(name,t,q)
        up=m['上']+m[jp+'眉上']-m['下']-m[jp+'眉下']
        focus=tense-worry
        for i,tilt in enumerate((-1.,0.,.7),1):
            name='eyebrow0'+str(i)+suffix
            t=zero.copy()
            lift=.0038*up+.0062*tilt*focus+(.0036 if i==2 else .0017)*smile
            lift+=.0021*m[wink]-.0008*tense
            if name in blink:
                lift-=closure*blink[name][:,2].max()
            t[:,2]=-np.clip(lift,-.007,.007)
            emit(name,t)
    return tracks


def ease_samples(values, passes):
    """Symmetric filter at the 60 Hz bake rate. Hold stationary intervals."""
    for _ in range(passes):
        p=np.pad(values,((2,2),(0,0)),mode='edge')
        values=(p[:-4]+4*p[1:-3]+6*p[2:-2]+4*p[3:-1]+p[4:])/16.
    return values


def ease_performance(world, pelvis, passes):
    # Filter rotations before solving contacts. quat() unwraps signs to
    # avoid averaging through a half-turn. No change to playback timing.
    for name,r in world.items():
        if name!='root':
            world[name]=matrix(ease_samples(quat(r),passes))
    return ease_samples(pelvis,passes)


def mesh_reader(path):
    """Read the external-buffer glTF accessors used by the character and stage."""
    model=json.loads(path.read_bytes())
    buffers={}
    def read(index):
        a=model['accessors'][index]
        view=model['bufferViews'][a['bufferView']]
        key=view['buffer']
        if key not in buffers:
            buffers[key]=(path.parent/model['buffers'][key]['uri']).read_bytes()
        dim={'SCALAR':1,'VEC3':3,'VEC4':4}[a['type']]
        dtype=np.dtype({5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']])
        offset=view.get('byteOffset',0)+a.get('byteOffset',0)
        stride=view.get('byteStride',dtype.itemsize*dim)
        return np.ndarray((a['count'],dim),dtype,buffers[key],offset,(stride,dtype.itemsize))
    return model,read


def shoe_support(path,xyz):
    """Rigid foot/ball vertices relative to the ankle, in the target bind pose."""
    model,read=mesh_reader(path)
    node,=[n for n in model['nodes'] if 'mesh' in n and 'skin' in n]
    names=[model['nodes'][j]['name'] for j in model['skins'][node['skin']]['joints']]
    points={'_l':[],'_r':[]}
    for part in model['meshes'][node['mesh']]['primitives']:
        attrs=part['attributes']
        if 'JOINTS_0' not in attrs:
            continue
        joints=read(attrs['JOINTS_0'])
        weights=read(attrs['WEIGHTS_0'])
        for dst in points:
            foot,ball=names.index('foot'+dst),names.index('ball'+dst)
            rigid=np.all((joints==foot)|(joints==ball)|(weights==0),axis=1)
            if rigid.any():
                points[dst].append(read(attrs['POSITION'])[rigid])
    return {dst:np.unique(np.vstack(values),axis=0)-xyz['foot'+dst] for dst,values in points.items()}


def waist_support(path,xyz,parent):
    """Sample the two sides of the actual belt, bows and upper skirt in the pelvic frame."""
    model,read=mesh_reader(path)
    node,=[n for n in model['nodes'] if 'mesh' in n and 'skin' in n]
    names=[model['nodes'][j]['name'] for j in model['skins'][node['skin']]['joints']]
    # Gloves and cuffs share materials with the train. Reject arm weights
    # before measuring support, including twists and corrective bones.
    def attached(name):
        while name and name!='pelvis':
            if name.startswith(('clavicle','upperarm','neck_')):
                return False
            name=parent.get(name)
        return name=='pelvis'
    keep=np.array([attached(n) for n in names])
    samples=[]
    height=xyz['spine_03'][1]-xyz['pelvis'][1]
    for part in model['meshes'][node['mesh']]['primitives']:
        if model['materials'][part['material']]['name'] not in ('Dress','DressTrain','GoldLeaves'):
            continue
        attrs=part['attributes']
        p=read(attrs['POSITION'])-xyz['pelvis']
        weight=(keep[read(attrs['JOINTS_0'])]*read(attrs['WEIGHTS_0'])).sum(1)
        samples.append(p[(weight>.5)&(p[:,1]>-.24*height)&(p[:,1]<.68*height)])
    return np.unique(np.vstack(samples),axis=0)


def leg_weight(x):
    t=np.clip(x,0.,1.)
    return t*t*(3-2*t)


def leg_side(frame,axis):
    # Transport the thigh's local hinge axis by the shortest swing that
    # aligns its downward direction with the hip-to-ankle vector. Projecting
    # the forward vector instead becomes singular when the leg kicks forward.
    down=-frame[:,:,1]
    lateral=frame[:,:,0]
    v=np.cross(down,axis)
    dot=(down*axis).sum(1,keepdims=True)
    w=np.cross(v,lateral)
    side=lateral+w+np.cross(v,w)/np.maximum(1.e-8,1+dot)
    projected=lateral-axis*(axis*lateral).sum(1,keepdims=True)
    return unit(np.where(dot<-.9999,projected,side))


def solve_legs(pelvis,world,xyz,base,P,R,scale,origin,easing,soles):
    def length(v):
        return np.linalg.norm(v,axis=-1)
    legs=[]
    for src,dst in [('左','_l'),('右','_r')]:
        thigh=length(xyz['calf'+dst]-xyz['thigh'+dst])
        shin=length(xyz['foot'+dst]-xyz['calf'+dst])
        ik=src+'足ＩＫ'
        foot=P[ik]*scale
        foot[:,[0,2]]-=scale*origin[[0,2]]
        foot[:,1]+=xyz['foot'+dst][1]-base[ik][1]*scale
        toe=unit(P[src+'つま先ＩＫ']-P[ik])
        height=foot[:,1]-xyz['foot'+dst][1]
        frame=R[src+'足']
        if easing:
            foot=ease_foot(foot,easing)
            toe=unit(ease_samples(toe,easing))
            frame=matrix(ease_samples(quat(frame),easing))
        off=apply(world['pelvis'],xyz['thigh'+dst]-xyz['pelvis'])
        side=leg_side(frame,unit(foot-pelvis-off))
        # PMD uses a one-link toe target. The foot IK control may rotate
        # upside down in a turn, so take its toe direction but not its roll.
        flat=np.cross([0.,1.,0.],toe)
        contact=1-leg_weight((height-.002)/.09)
        grounded=contact*leg_weight((length(flat)-.40)/.48)
        lateral=side+(unit(flat)-side)*grounded[:,None]
        degenerate=length(np.cross(toe,lateral))<1.e-6
        fallback=np.where((length(flat)>.1)[:,None],flat,[1.,0.,0.])
        lateral=np.where(degenerate[:,None],fallback,lateral)
        neutral=base[src+'つま先ＩＫ']-base[ik]
        footR=basis(toe,lateral)@tr(basis(neutral,[1.,0.,0.]))
        if easing:
            footR=matrix(ease_samples(quat(footR),1))
        world['foot'+dst]=footR
        sole=soles[dst]
        floor=np.array([-np.min(sole@r[1]) for r in footR])
        foot[:,1]=floor+(1.-contact)*np.maximum(0.,foot[:,1]-floor)
        free=length(pelvis+off-foot)-(thigh+shin-.002)
        limit=thigh+shin-.002+np.maximum(0.,free)*(1.-contact)
        legs.append((dst,thigh,shin,foot,off,frame,contact,limit))

    # Project the pelvis onto the intersection of the planted legs' reach
    # spheres. A free swing leg can retract rather than push the hips down.
    # Smooth the correction between projections, then recheck both feet.
    p=pelvis.copy()
    for i in range(4+3*easing):
        if i and i <= 3*easing:
            p=pelvis+ease_samples(p-pelvis,1)
        for dst,thigh,shin,foot,off,frame,contact,limit in legs:
            delta=p+off-foot
            p-=unit(delta)*np.maximum(0.,length(delta)-limit)[:,None]
    for dst,thigh,shin,foot,off,frame,contact,limit in legs:
        h=p+off
        axis=unit(foot-h)
        legLen=np.clip(length(foot-h),abs(thigh-shin)+.001,thigh+shin-.002)
        if easing:
            # Round the transition to full extension only in free flight.
            excess=length(foot-h)-(thigh+shin-.002)
            legLen-=(1.-contact)*.025*np.log1p(np.exp(-np.abs(excess)/.025))
        foot=h+axis*legLen[:,None]
        side=leg_side(frame,axis)
        kneeDir=unit(np.cross(axis,side))
        along=(thigh**2-shin**2+legLen**2)/(2*legLen)
        knee=h+axis*along[:,None]+kneeDir*np.sqrt(np.maximum(0,thigh**2-along**2))[:,None]
        for n,child,v in [('thigh','calf',knee-h),('calf','foot',foot-knee)]:
            world[n+dst]=basis(v,side)@tr(basis(xyz[child+dst]-xyz[n+dst],[1,0,0]))
    return p


def distribute_head(world, easing):
    """Split the complete head-to-chest swing over Cinderella's two pivots.

    PMD clips can animate almost all lateral flexion on the skull while
    keeping the neck vertical. A taller target neck needs the motion at
    both joints. Work in the chest frame so torso lean remains untouched.
    """
    torso=world['spine_03']
    def angles(rotation):
        r=tr(torso)@rotation
        return np.column_stack((np.arctan2(r[:,0,2],r[:,2,2]),
                                -np.arcsin(np.clip(r[:,1,2],-1.,1.)),
                                np.arctan2(r[:,1,0],r[:,1,1])))

    def compose(a):
        r=torso
        for axis,angle in zip((1,0,2),a.T):
            q=np.zeros((len(a),4))
            q[:,axis]=np.sin(angle*.5)
            q[:,3]=np.cos(angle*.5)
            r=r@matrix(q)
        return r

    target=angles(world['head'])
    authored=angles(world['neck_01'])
    # Keep small nods and turns. Use a smooth shoulder for the larger
    # motions and less lateral flexion when the head is also turning.
    if easing:
        target=ease_samples(target,2*easing)
        target[:,2:]=ease_samples(target[:,2:],3*easing)
    start=np.deg2rad([32.,15.,4.])
    extent=np.deg2rad([22.,15.,13.])
    amount=np.abs(target)
    target=np.sign(target)*(np.minimum(amount,start)+extent*np.tanh(
        np.maximum(0.,amount-start)/extent))
    target[:,2]*=1.-.22*(target[:,0]/np.deg2rad(54.))**2
    # Retain part of a separately keyed neck gesture without allowing
    # counter-rotation to put the whole bend back on the skull.
    shared=target*np.array([.52,.46,.59])
    residual=authored-shared
    neck=shared+.20*np.clip(residual,-np.deg2rad(9.),np.deg2rad(9.))
    world['neck_01']=compose(neck)
    world['head']=compose(target)


def pose_fingers(world, rest, base, source_rot, src, dst, easing):
    """Transfer finger curls in the palm frame, then pivot on the target's own hinges."""
    sign=1 if dst=='_l' else -1
    wrist=src+'手首'
    frame=basis(sign*(base[src+'中指１']-base[wrist]),-sign*np.array([0.,0.,1.]))

    def angles(digit,first):
        parent=wrist
        result=[]
        for i in range(first,first+3):
            name=src+digit+'０１２３'[i]
            delta=tr(source_rot[parent])@source_rot[name]
            q=quat(frame.T@delta@frame)
            if easing:
                q=ease_samples(q,easing)
            result.append((np.degrees(2*np.arctan2(q[:,:3],q[:,3:]))+180)%360-180)
            parent=name
        return result

    def rotate_digit(digit, rotations):
        parent='hand'+dst
        for i,(x,y,z) in enumerate(rotations,1):
            name=f'{digit}_0{i}'+dst
            bind=rest[name][:3,:3]
            delta=np.eye(3)
            for axis,angle in ((2,z),(1,y),(0,x)):
                if np.ndim(angle)==0 and angle==0:
                    continue
                half=np.deg2rad(np.broadcast_to(angle,len(world[parent])))*.5
                q=np.zeros((len(half),4))
                q[:,axis],q[:,3]=np.sin(half),np.cos(half)
                delta=delta@matrix(q)
            world[name]=world[parent]@bind@delta@bind.T
            parent=name

    closures=[]
    for jp,en,converge in [('人指','index',3.),('中指','middle',-.5),
                           ('薬指','ring',-1.),('小指','pinky',-2.)]:
        m,p,d=angles(jp,1)
        # The source extends the distal curl beyond a right angle. Share
        # some flexion with the middle joint, leaving it free when pointing.
        root=np.clip(.83*m[:,1],-18.,68.)
        middle=np.clip(.91*p[:,1]+.09*np.maximum(0.,d[:,1]-50.),-6.,74.)
        end=np.clip(.35*d[:,1]+.18*middle,-5.,np.clip(.70*middle+8.,8.,43.))
        closed=leg_weight((root+middle+end-40.)/131.)
        closures.append(closed)
        spread=np.clip(m[:,2],-16.,16.)*.58*(1.-closed)+converge*closed
        if en=='pinky':
            # A staggered release of the two short fingers can otherwise
            # sweep the little fingertip through the neighbouring nail.
            spread=np.maximum(spread,ring_spread-1.5)
        if en=='ring':
            ring_spread=spread
        roll=10.*closed if en=='pinky' else 0.
        rotate_digit(en,[(roll,root,spread),(0,middle,0),(0,end,0)])

    # The PMD may leave thumb zero at bind throughout a fist. Oppose
    # the metacarpal as the fingers close, keeping independent thumb keys.
    closed=np.mean(closures,axis=0)
    a,b,c=angles('親指',0)
    rotate_digit('thumb',[
        (np.clip(a[:,0]+65.*closed,-20.,78.),np.clip(a[:,1]+13.*closed,-20.,30.),a[:,2]*.5),
        (0,np.clip(.55*b[:,1]-6.*closed,-16.,24.),np.clip(-.50*b[:,2],-18.,17.)),
        (0,np.clip(.82*c[:,2]+.4*c[:,1],-12.,44.),0)])


def arm_planes(world, rest, xyz, easing):
    """Transport the bend plane without replacing the hand or changing the arm's FK endpoints."""
    for suffix in ('_l','_r'):
        arm,fore,palm=(n+suffix for n in ('upperarm','lowerarm','hand'))
        a,b=unit(xyz[fore]-xyz[arm]),unit(xyz[palm]-xyz[fore])
        u,v=apply(world[arm],a),apply(world[fore],b)
        def swing(start,end):
            axis=np.cross(start,end)
            q=np.column_stack((axis,1.+np.sum(start*end,axis=1)))
            if np.any(np.linalg.norm(q,axis=1)<1.e-6):
                raise ValueError('Singular arm swing')
            return matrix(q)

        # Measure pronation relative to a twist-free swing from the
        # clavicle. An elbow normal alone becomes undefined at extension
        # and can wind one full turn when the arm straightens.
        clavicle=world['clavicle'+suffix]
        neutral=swing(apply(clavicle,a),u)@clavicle
        fore_neutral=swing(apply(neutral,b),v)@neutral
        wrist_bind=rest[palm][:3,:3]
        delta=quat(tr(wrist_bind)@tr(fore_neutral)@world[palm]@wrist_bind)
        roll=2*np.arctan2(delta[:,:3]@(wrist_bind.T@b),delta[:,3])
        roll=np.unwrap((roll+np.pi)%(2*np.pi)-np.pi)
        # Follow the anatomical hinge as long as it agrees with the
        # palm. A bounded, periodic correction cannot inject extra turns
        # into the shoulder and counter-rotate the wrist to compensate.
        axis=apply(neutral,rest[fore][:3,1])
        cross=np.cross(v,u)
        bend=np.linalg.norm(cross,axis=1)
        hit=unit(cross)
        theta=np.arctan2(np.sum(np.cross(axis,hit)*u,axis=1),np.sum(axis*hit,axis=1))
        share=.61*roll
        share+=.56*leg_weight((bend-.06)/.36)*np.sin(theta-share)
        share=np.clip(share,roll-np.deg2rad(85.),roll+np.deg2rad(85.))
        if easing:
            share=ease_samples(share[:,None],easing)[:,0]
        half=share[:,None]*.5
        world[arm]=neutral
        world[fore]=fore_neutral@matrix(np.column_stack((np.sin(half)*b,np.cos(half))))


def deformation_tracks(local):
    """Use the target rig's roll and hinge helpers after IK, with no extra joint translation."""
    for side in ('_l','_r'):
        def component(driver,axis):
            q=local[driver+side]
            angle=2*np.arctan2(q[:,axis],q[:,3])
            return np.unwrap((angle+np.pi)%(2*np.pi)-np.pi)
        def drive(name,axis,angle):
            q=np.zeros_like(local['pelvis'])
            q[:,3]=np.cos(.5*angle)
            q[:,axis]=np.sin(.5*angle)
            local[name+side]=q
        # The helper at the joint takes the full axial rotation, while
        # the middle of the segment takes half. Keep bend out of twist.
        wrist=component('hand',0)
        drive('wrist_correctiveRoot',0,wrist)
        drive('lowerarm_twist_01',0,.5*wrist)
        for driver in ('lowerarm','calf'):
            # The angle between the two longitudinal axes remains
            # well-defined when pronation crosses a half-turn.
            bend=np.arccos(np.clip(matrix(local[driver+side])[:,0,0],-1.,1.))
            drive(driver+'_correctiveRoot',1,(.125 if driver=='lowerarm' else .5)*bend)
        drive('calf_twist_01',0,.5*component('foot',0))


def ease_foot(goal, passes):
    # Let starts/stops round off, but keep planted targets within 2 mm.
    smooth=ease_samples(goal,passes)
    speed=np.linalg.norm(np.diff(goal,axis=0),axis=1)
    rest=np.r_[True,speed<.0004] & np.r_[speed<.0004,True]
    delta=smooth-goal
    distance=np.linalg.norm(delta,axis=1)
    alpha=np.minimum(1.,.002/np.maximum(distance,1.e-9))
    return goal+np.where(rest,alpha,1.)[:,None]*delta


def hold_prop(world, rest, parent, grip):
    """Use local finger rotations and the hand-local collision envelope from the bound prop."""
    data=json.loads(grip.read_bytes())
    palm=data['hand']
    for name,values in data['fingers'].items():
        # Keep every finger attached to the animated wrist. Apply the
        # authored joint deltas in hierarchy order after motion filtering.
        if name not in world or not name.endswith(palm[-2:]):
            raise ValueError('Unknown grip bone '+name)
        bind=rest[name][:3,:3]
        world[name]=world[parent[name]] @ bind @ matrix(np.array([values]))[0] @ bind.T
    bind=rest[palm][:3,:3]
    mic=(palm,bind @ data['microphone']) if 'microphone' in data else None
    return [(palm,bind @ c['offsetA'],bind @ c['offsetB'],c['radius']) for c in data['capsules']],mic


def bake(content,directory,start,end,out,body_only=False,easing=3,grip=None,motion_path=None):
    skeleton='Characters/Cinderella/Client/Default/Cinderella.skeleton'
    bones=json.loads((content/skeleton).read_text(encoding='utf8'))['bones']
    rest={'':np.eye(4)}
    parent={}
    for b in bones:
        name=b['name'];parent[name]=b['parent']
        rest[name]=rest[b['parent']]@np.array(b['localBind']).reshape(4,4).T
    xyz={n:m[:3,3] for n,m in rest.items()}
    frames=np.arange(start*2,end*2+1)/2.
    base,P,R=source(directory,frames,motion_path)
    world={'root':np.tile(np.eye(3),(len(frames),1,1))}
    world['pelvis']=R['下半身']
    for spine,t in [('spine_01',.40),('spine_02',.74)]:
        world[spine]=matrix(slerp(quat(R['下半身']),quat(R['上半身']),t))
    world['spine_03']=R['上半身２']
    world['neck_01']=R['首']
    world['head']=R['頭']
    # Match the A-pose in each arm segment before applying the motion.
    for src,dst in [('左','_l'),('右','_r')]:
        # Transfer the shoulder line as well as the arm direction.
        source_line=base[src+'腕']-base[src+'肩']
        target_line=xyz['upperarm'+dst]-xyz['clavicle'+dst]
        shoulder=basis(source_line,[0,1,0])@tr(basis(target_line,[0,1,0]))
        world['clavicle'+dst]=R[src+'肩']@shoulder
        for n,child,s,tail in [('upperarm','lowerarm','腕','ひじ'),('lowerarm','hand','ひじ','手首'),
                               ('hand','middle_01','手首','中指１')]:
            axis=base[src+tail]-base[src+s]
            tgt=xyz[child+dst]-xyz[n+dst]
            correction=basis(axis,[0,0,1])@tr(basis(tgt,[0,0,1]))
            world[n+dst]=R[src+s]@correction
    def length(v):
        return np.linalg.norm(v,axis=-1)
    thigh=length(xyz['calf_l']-xyz['thigh_l'])
    shin=length(xyz['foot_l']-xyz['calf_l'])
    scale=(thigh+shin)/(length(base['左足']-base['左ひざ'])+length(base['左ひざ']-base['左足首']))
    srcHip=.5*(P['左足']+P['右足'])
    refHip=.5*(base['左足']+base['右足'])
    focus=(srcHip.min(0)+srcHip.max(0))*.5-refHip
    origin=refHip+focus*[1,0,1]
    pelvis=xyz['pelvis']+scale*(srcHip-origin)
    if easing:
        pelvis=ease_performance(world,pelvis,easing)
    distribute_head(world,easing)
    for src,dst in [('左','_l'),('右','_r')]:
        pose_fingers(world,rest,base,R,src,dst,easing)
    target=content/'Characters/Cinderella/Cinderella-Skeletal.gltf'
    soles=shoe_support(target,xyz)
    pelvis=solve_legs(pelvis,world,xyz,base,P,R,scale,origin,easing,soles)
    from ArmClearance import clear_arms
    props,mic=hold_prop(world,rest,parent,grip) if grip else ((),None)
    clear_arms(world,xyz,parent,props,mic,waist_support(target,xyz,parent))
    arm_planes(world,rest,xyz,easing)
    from LimbTwist import split_limb_twist
    limb_poses=split_limb_twist(world,rest)
    local={}
    for n,r in world.items():
        if n=='root':continue
        bind=rest[n][:3,:3]
        local[n]=quat(tr(bind)@tr(world[parent[n]])@r@bind)
    deformation_tracks(local)
    local.update(limb_poses)
    tracks=[]
    for n,q in local.items():
        if n not in rest:continue
        bind=rest[n][:3,:3]
        t=(pelvis-xyz['pelvis'])@bind if n=='pelvis' else np.zeros((len(frames),3))
        keys=[dict(time=i/60,translation=p.tolist(),rotation=u.tolist()) for i,(u,p) in enumerate(zip(q.round(7),t.round(7)))]
        tracks.append(dict(bone=n,keys=keys))
    if not body_only:
        tracks.extend(face_tracks(content,directory,frames,rest,R,motion_path,world['head']))
    data=dict(version=2,skeleton=skeleton,sourceFrameRate=30,sampleRate=60,constraintsBaked=True,
              duration=(end-start)/30,tracks=tracks)
    out.write_text(json.dumps(data,allow_nan=False,separators=(',',':')),encoding='utf8')
    print(out,len(tracks),'tracks',len(frames),'samples, hip bounds',pelvis.min(0),pelvis.max(0))
    print("range",frames[[0,-1]],"scale",scale,"origin",origin)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('--start',type=int,default=0)
    parser.add_argument('--end',type=int,required=True)
    parser.add_argument('--content',type=Path,default=Path('Projects/HatsuneMiku/Content'))
    parser.add_argument('--motion', type=Path, help='Body and face VMD path (default: SOURCE/Motion.vmd)')
    parser.add_argument('--body-only',action='store_true',help='Skip facial performance')
    parser.add_argument('--grip',type=Path,help='Blender grip and collision capsules for a handheld prop')
    parser.add_argument('--easing',type=int,choices=range(7),default=3,
                        help='Symmetric 60 Hz smoothing passes before IK. Use 0 for direct motion.')
    opt=parser.parse_args()
    if not 0<=opt.start<opt.end:parser.error('Check the source frame interval')
    bake(opt.content,opt.source,opt.start,opt.end,opt.out,opt.body_only,opt.easing,opt.grip,opt.motion)
