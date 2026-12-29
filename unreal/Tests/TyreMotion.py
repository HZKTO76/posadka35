"""Whole-wheel checks for the split R13 and MT profiles after the shoulder fixes."""
from pathlib import Path
import subprocess

import numpy as np

from LandingTrace import SOURCE, dims, plane, shape
from TyreDispatch import compile_body, compression_stage, contact_body, dispatch, previous_sector
from TornContact import compression, seated, tread_mask
from TyreFootprint import normals
from TyreSurface import offset, smooth


def shoulder_material(folder):
    # The original shoulder test protects the entire tread and unweighted
    # wheel. Preserve it as an intermediate comparison, before the later
    # R13 channel and MT slip corrections. No checkout or network needed.
    ref = '653d6bc627e72842f6b8d4997dea0071ca9a211d'
    data = subprocess.check_output(['git','show',ref+':unreal/Content/Python/make_materials.py'],
                                   cwd=Path(__file__).resolve().parent)
    target = Path(folder)/'shoulder.py'
    target.write_bytes(data)
    return target


def validate_trace(frames):
    for key,r in frames.items():
        if ('rebound' not in r or not np.isfinite(list(r.values())).all() or
                not 0.<=r['rebound']<=1. or not 0.<=r['weight']<=1. or
                (r['weight'] and r['rebound'])):
            raise ValueError(('invalid BankCapture rebound or contact',key))
    for model in (3,17):
        for side in (-1,1):
            rows = [r for k,r in frames.items() if k[:2]==(model,side)]
            if len(rows)!=336 or not any(r['rebound']>0. for r in rows):
                raise ValueError(('missing unloaded profile',model,side))


def unit(x):
    return x/np.linalg.norm(x)


def cpu(p,r,lugs,compressed=True):
    # Reconstruct the contact from C++ telemetry, independently of DXC.
    # Gravity and the road normal need not coincide on a banked landing.
    weight, rebound = r['weight'], r['rebound']
    up = unit(np.array([r['ux'],r['uz']]))
    n = plane(r)
    blend = weight+(1.-weight)*smooth(0.,.25,weight)
    axis = -unit((1.-blend)*up+blend*unit(n[[0,2]]))
    drop, side, rim = r['drop'], r['side'], r['flange']
    road = lugs is None
    q = p+offset(p,drop,1.,0.,side,rim,axis.copy(),True,r['shift'],r['angle'],
                 r['arc'],heel=True,rebound=rebound,road_tread=road)
    return seated(p,q,n,r['height'],drop*(1.-rebound),rim,side,weight,
                  lugs=lugs,first_down=axis,heel=True,samara=road,tear=1.,compressed=compressed)


def profile(vertices,faces,model):
    p = vertices[:,:3]
    radius = np.hypot(p[:,0],p[:,2])
    if model==3:
        # Only the channels under the crown and the outer wall may move.
        band = (radius>26.8) & (abs(p[:,1])<7.35)
        wall = abs(p[:,1])>7.
        return None, ~(band|wall)
    lugs = tread_mask(vertices,faces,np.arange(len(p)))
    return lugs, lugs | (abs(p[:,1])<=7.)


def live_shaders(stack,dxc):
    body = contact_body(SOURCE)
    base = body.replace(compression_stage(body),'')
    return tuple(dispatch(stack,compile_body(dxc,text),65536) for text in (previous_sector(base),base,body))


def live_pose(vertices,r,mask,shoulder,shaders):
    """Isolate crown/shoulder travel from the stamped-sector correction."""
    p = vertices[:,:3]
    prior,actual,live = (shape(vertices,r,s) for s in shaders)
    lugs,fixed = mask
    if lugs is not None:
        fixed = fixed | (r['side']*p[:,1]<=0.)
        if not r['weight'] or 10.23*abs(r['c21'])<=.2:
            fixed = np.ones(len(p),bool)
    if not np.array_equal(shoulder[fixed],prior[fixed]):
        raise ValueError(('unrelated wheel motion',r['id'],r['side'],r['tick']))
    # A folded stamp needs a tear or an unseated bead on that face.
    radius = np.hypot(p[:,0],p[:,2])
    folding = ((p[:,1]*r['side']>0.) & (p[:,0]>=.82*radius-1.e-5) &
               (radius>r['flange']-1.e-5)) | (p[:,1]*r['shift']>0.)
    outside = (abs(p[:,1])<8.) | ~folding
    if not np.array_equal(actual[outside],prior[outside]):
        raise ValueError(('unrelated stamp motion',r['id'],r['side'],r['tick']))
    scale = dims(r)
    move = 10.*np.linalg.norm((prior-shoulder)*scale,axis=1).max()
    sector = 10.*np.linalg.norm((actual-prior)*scale,axis=1).max()
    if (not np.isfinite([move,sector]).all() or sector>.15 or
            move>(.08 if lugs is not None else 1.9)):
        raise ValueError(('unexpected profile movement',r['id'],r['side'],r['tick'],move,sector))
    expected = compression(actual,plane(r),r['height'],r['drop'],r['flange'],r['weight'],1.,
                           rest=p,trail_side=r['side'] if lugs is not None else 0.)
    error = 10.*np.linalg.norm((live-expected)*scale,axis=1).max()
    if (not np.isfinite(error) or error>.001 or
            not np.array_equal(live[:,1],actual[:,1]) or
            (expected is actual and not np.array_equal(live,actual))):
        raise ValueError(('tread projection',r['id'],r['side'],r['tick'],error))
    return live,actual,prior,move,sector


def compare(vertices, faces, r, mask, shoulder, shaders):
    p = vertices[:,:3]
    scale = dims(r)
    actual,base,prior,move,sector = live_pose(vertices,r,mask,shoulder,shaders)
    expected = cpu(p,r,mask[0])
    ref = normals(p*scale,faces)
    n = normals(actual*scale,faces)
    area = np.linalg.norm(n,axis=1)*50.
    turns = int(((n*ref).sum(1)<0.).sum())
    low = [10.*((q@plane(r)).min()+r['height']) for q in (shoulder,actual,expected,base)]
    def peak(delta):
        return 10.*np.linalg.norm(delta*scale,axis=1).max()

    error, wpo = peak(actual-expected), peak(actual-p)
    cpu_base = cpu(p,r,mask[0],compressed=False) if not np.array_equal(base,actual) else expected
    values = dict(profile_mm=move, sector_mm=sector, prior_cpu_mm=peak(prior-cpu_base),
                  cpu_mm=error, cpu_height_mm=abs(low[1]-low[2]),
                  current_low_mm=low[1], current_wpo_mm=wpo, current_turns=turns,
                  current_min_mm2=area.min(), lift_mm=low[3]-low[0],
                  prior_low_mm=low[3], tread_lift_mm=low[1]-low[3])
    if (not np.isfinite(list(values.values())).all() or turns or area.min()<=0. or
            wpo>120. or low[1]<-4.77 or not -.001<=values['lift_mm']<=.02 or
            not -.001<=values['tread_lift_mm']<=3.*r['scale']+.001 or
            (low[3]<0. and low[1]>.001) or error>.005 or values['cpu_height_mm']>.001):
        raise ValueError(('current tyre regression',r['id'],r['side'],r['tick'],values))
    return values


def require_motion(rows):
    for model in (3,17):
        for side in (-1,1):
            group = [r for r in rows if (r['id'],r['side'])==(model,side)]
            peak = max(r['profile_mm'] for r in group)
            # Lower bounds reject an accidentally repeated baseline shader.
            if peak < (1. if model==3 else .01) or max(r['tread_lift_mm'] for r in group)<2.9:
                raise ValueError(('missing profile response',model,side,peak))
            print(model,side,len(group),'profiles, max motion',peak,'mm, max CPU error',
                  max(r['cpu_mm'] for r in group),'mm, turns',sum(r['current_turns'] for r in group))
