"""Author short original 3rd-person DWL gestures on a private Skyrim SE skeleton.
Runtime artifacts are the generated animation clips, not the reference skeleton."""
from pathlib import Path
import json, math, sys
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial.transform import Rotation as R
from anim_skyrim import write_skyrim_animation,load_skyrim_animation,AnimationData,TrackData,Annotation
from read_skeleton import read_rig

def unit(v):
    n=np.linalg.norm(v)
    if n<1e-8:raise ValueError('degenerate axis')
    return v/n

def aim(x,y):
    a,b=unit(x),unit(y);c=np.cross(a,b);l=np.linalg.norm(c);d=float(np.clip(a@b,-1.,1.))
    if l<1e-7:
        return R.identity() if d>0 else R.from_rotvec(unit(np.cross(a,[0,1,0] if abs(a[1])<.8 else [1,0,0]))*np.pi)
    return R.from_rotvec(c/l*math.atan2(l,d))

def get_world(sk,qs):
    tr=[];rot=[]
    for i,pose in enumerate(sk.reference_pose):
        j=sk.parents[i];q=qs[i];p=np.asarray(pose.translation)
        if j>=0:p=tr[j]+rot[j].apply(p);q=rot[j]*q
        tr.append(p);rot.append(q)
    return tr,rot

def ik(sk,q,side,goal,twist,elbow_bias,outward=1.0):
    tags=('RUar','RLar','RHnd') if side>0 else ('LUar','LLar','LHnd')
    arm,fore,hand=(next(i for i,n in enumerate(sk.bones) if n.endswith(f'[{tag}]')) for tag in tags)
    tr,rt=get_world(sk,q)
    sh=tr[arm]
    u0=np.asarray(sk.reference_pose[fore].translation)
    l0=np.asarray(sk.reference_pose[hand].translation)
    a,b=np.linalg.norm(u0),np.linalg.norm(l0)
    step=goal-sh
    dl=float(np.clip(np.linalg.norm(step),abs(a-b)+.1,a+b-.3))
    dd=unit(step)
    pole=np.array([side*outward,-.3+elbow_bias,.15])
    bend=unit(pole-dd*(pole@dd))
    reach=(a*a-b*b+dl*dl)/(2*dl)
    elbow=sh+dd*reach+bend*math.sqrt(max(0.,a*a-reach*reach))
    target=sh+dd*dl
    u=unit(elbow-sh);l=unit(target-elbow)
    arm_base=rt[sk.parents[arm]]*q[arm]
    arm_world=aim(arm_base.apply(u0),u)*arm_base
    # Preserve arm axis and align the natural elbow hinge plane when possible.
    normal_want=unit(np.cross(u,l))
    natural_l=arm_world.apply(q[fore].apply(l0))
    normal_now=unit(np.cross(u,natural_l))
    twist_elbow=math.atan2(u@np.cross(normal_now,normal_want),float(normal_now@normal_want))
    arm_world=R.from_rotvec(u*float(np.clip(twist_elbow,-.92,.92)))*arm_world
    q[arm]=rt[sk.parents[arm]].inv()*arm_world
    fore_base=arm_world*q[fore]
    fore_world=aim(fore_base.apply(l0),l)*fore_base
    q[fore]=arm_world.inv()*fore_world
    # Roll the wrist rather than rotating the entire forearm/clip through the body.
    q[hand]=q[hand]*R.from_euler('zyx',(twist*.72,twist*.22,-abs(twist)*.16),degrees=True)

def interpolate(points,t):
    return PchipInterpolator([x[0] for x in points],np.array([x[1:] for x in points]),axis=0)(t)

# controls = time, outwards, forward, height, wrist roll, torso twist, head look,
# finger curl; normalized by duration, distances in Skyrim units.
profiles={
 'equip':(34,None,[(0,0,0,0,0,0,0,0),(.10,1,1,2,-4,1,1,0),
   (.30,5,-4,10,-17,5,7,.35),(.56,2,-1,2,-29,8,10,.74),
   (.68,1,-1,2,-20,5,6,.58),(.84,3,2,5,-7,3,4,.25),(1,0,0,0,0,0,0,0)]),
 'lantern_on':(31,(.667,'OAR.DWL_LanternOnCue'),[(0,0,0,0,0,0,0,0),(.10,0,1,2,3,1,2,.14),
   (.37,5,-3,9,24,7,9,.58),(.57,2,-1,2,38,8,10,.85),(.66,1,.2,3,15,7,7,.83),
   (.77,3,1,7,4,4,5,.35),(1,0,0,0,0,0,0,0)]),
 'lantern_off':(29,(.600,'OAR.DWL_LanternOffCue'),[(0,0,0,0,0,0,0,0),(.12,1,1,3,-8,2,3,.12),
   (.37,5,3,10,-31,5,8,.37),(.55,1,2,5,-36,7,10,.56),(.69,0,-.5,2,-19,7,8,.71),
   (.78,3,-1,5,-8,4,4,.30),(1,0,0,0,0,0,0,0)]),
}
mounts={
 '':(1,np.array([19.0,-10.7,78.8])),
 '_fr':(1,np.array([18.1,11.0,78.8])),
 '_fl':(-1,np.array([-18.1,11.0,78.8])),
}

def make(sk,kind,suffix,side,contact):
    framecount,cue,controls=profiles[kind]
    duration=(framecount-1)/30
    rest=[R.from_quat(p.rotation) for p in sk.reference_pose]
    # Both masked layers enter the carrier. Never leave either arm at its reference A-pose.
    hand=39 if side>0 else 38
    fore=32 if side>0 else 29
    def relaxed(hand_side):
        return np.array([hand_side*17.8,1.9,72.8])
    neutral=relaxed(side)
    settle_frames=5
    moving_frames=framecount-1-settle_frames
    tracks=[TrackData() for _ in rest]
    measurements=[]
    for j in range(framecount):
        t=min(1.,j/moving_frames)
        dx,dy,dz,wrist,torso,head,grip=interpolate(controls,t)
        q=rest.copy()
        reach=float(np.clip(1.6*math.sin(math.pi*t)**1.69,0.,1.))
        goal=neutral*(1-reach)+contact*reach+np.array([side*dx,dy,dz])
        ik(sk,q,-side,relaxed(-side),0.,-.70,.22)
        ik(sk,q,side,relaxed(side),0.,-.70,.22)
        # Blend from a repeatable relaxed elbow solution so the arm can't snap
        # from the reach plane directly into its idle plane on the last frames.
        poised=rest.copy()
        ik(sk,poised,side,goal,side*wrist,-.20 if suffix else -.62,.65)
        w=float(np.clip(t/.17,0.,1.)*np.clip((1.-t)/.26,0.,1.))
        w=w*w*(3.-2.*w)
        for k in ((30,31,32,39) if side>0 else (27,28,29,38)):
            delta=(q[k].inv()*poised[k]).as_rotvec()
            q[k]=q[k]*R.from_rotvec(w*delta)
        for i,name in enumerate(sk.bones):
            if f'NPC {"R" if side>0 else "L"} Finger' in name:
                digit=name.split('Finger',1)[1].split(' ',1)[0]
                if len(digit)==2 and digit.isdigit():
                    amp=(9.0 if digit[0]=='0' else 20.0)*(0.8 if digit[1]=='0' else 1.0)
                    q[i]=q[i]*R.from_euler('x',amp*grip,degrees=True)
        tr,_=get_world(sk,q)
        measurements.append([j/30,*tr[hand],*tr[fore],*tr[38 if side>0 else 39]])
        for i,p in enumerate(sk.reference_pose):
            a=q[i].as_quat()
            if tracks[i].rotations and np.dot(a,tracks[i].rotations[-1])<0:a=-a
            tracks[i].rotations.append(a.tolist())
            tracks[i].translations.append(p.translation)
            tracks[i].scales.append(p.scale)
    annotations=[Annotation(duration-.035,"OffsetStop")]
    if cue is not None:annotations.insert(0,Annotation(*cue))
    # Sparse arm/hand binding. Do not emit Root, COM, Pelvis, either leg, spine or head
    # into an arm carrier. Keep exact local rotations using an interleaved 64-bit clip.
    parts=('Clavicle','UpperArm','UpperarmTwist','Forearm','Hand','Finger')
    ids=[i for i,n in enumerate(sk.bones) if n.startswith(('NPC L ','NPC R ')) and any(k in n for k in parts)]
    assert len(ids)==46
    anim=AnimationData(duration=duration,num_frames=framecount,num_tracks=len(ids),bone_names=[sk.bones[i] for i in ids],
        tracks=[tracks[i] for i in ids],track_to_bone_indices=ids,original_skeleton_name=sk.name,
        blend_hint=0,annotations=annotations,compression='INTERLEAVED')
    return anim,measurements

def validate(path,anim,m,side,kind):
    rr=load_skyrim_animation(str(path));data=path.read_bytes()
    assert data[16]==8 and rr.compression=='INTERLEAVED' and rr.num_tracks==anim.num_tracks and rr.num_frames==anim.num_frames
    assert rr.original_skeleton_name==anim.original_skeleton_name and rr.track_to_bone_indices==anim.track_to_bone_indices
    assert not rr.root_motion and len(rr.annotations)==len(anim.annotations)
    allowed={27,28,29,30,31,32,38,39}|set(range(52,60))|set(range(67,97))
    assert set(rr.track_to_bone_indices)==allowed
    for bone,track in zip(rr.track_to_bone_indices,rr.tracks):
        qs=np.asarray(track.rotations)
        assert np.min(np.abs(np.einsum('ij,ij->i',qs[-6:],np.tile(qs[0],(6,1)))))>.9999
        if rr.bone_names[rr.track_to_bone_indices.index(bone)].startswith('NPC L ' if side>0 else 'NPC R '):
            assert np.min(np.abs(qs@qs[0]))>.9999
    for a,b in zip(rr.annotations,anim.annotations):assert a.text==b.text and abs(a.time-b.time)<1e-4
    for a,b in zip(anim.tracks,rr.tracks):
        assert np.allclose(a.translations,b.translations,atol=.02)
        assert np.min(np.abs(np.einsum('ij,ij->i',a.rotations,b.rotations)))>.997
    xy=np.array(m)[:,1:4]
    travel=float(np.max(np.linalg.norm(xy-xy[0],axis=1)))
    assert 7<travel<27 and min(side*xy[:,0])>13,(travel,xy)
    passive=np.array(m)[:,7:10]
    assert np.max(np.linalg.norm(passive-passive[0],axis=1))<.001
    assert 16<abs(passive[0,0])<20
    assert np.linalg.norm(xy[0]-xy[-1])<.001
    return {'file':path.name,'rig_bones':rr.num_tracks,'frames':rr.num_frames,'duration_seconds':round(rr.duration,4),
            'cue':None if kind=='equip' else {'event':rr.annotations[0].text,'at_seconds':round(rr.annotations[0].time,4)},
            'wrist_excursion_game_units':round(travel,2),'active_hand':'right' if side>0 else 'left',
            'passive_pose':'held relaxed at side','settle_frames':5,'root_motion':False,'root_pelvis_spine_legs_bound':False,'exit_event':rr.annotations[-1].text,'track_map':rr.track_to_bone_indices,'compression':'INTERLEAVED','binary_roundtrip':'pass'}

if __name__=='__main__':
    sk=read_rig(sys.argv[1]);assert len(sk.bones)==99
    dest=Path(sys.argv[2]);dest.mkdir(parents=True,exist_ok=True);report=[]
    for suf,(side,point) in mounts.items():
        for kind in profiles:
            anim,wrist=make(sk,kind,suf,side,point)
            path=dest/(f'dwl_{kind}{suf}.hkx')
            write_skyrim_animation(str(path),anim,ptr_size=8)
            report.append(validate(path,anim,wrist,side,kind))
    print(json.dumps(report,indent=2))
