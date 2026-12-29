"""Read P35M and the actual CPU and HLSL contact code at the positions sampled by BankCapture.
Run from unreal/ after BankCapture.py. In contact.csv, loss is a controlled missing
visual hit, not evidence of a wheel leaving the road on one of the six routes.
Landing.csv replays a physical jump on three synthetic planes with CPD from BankGuard.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path

os.environ["OPENBLAS_NUM_THREADS"]=os.environ["OMP_NUM_THREADS"]="1"
import numpy as np
from PartialGrade import PROFILES, mesh, offset, seated, tread_mask, unit, normals, smooth
from TyreDispatch import compile_contact, dispatch

KEY=("road","id","side","wet","camber","tick","partial")
TICKS=(2,11,22,28,60)


def read(path):
    with path.open() as fp:
        ret={tuple(int(r[k]) for k in KEY):{k:float(a) for k,a in r.items()}
             for r in csv.DictReader(fp) if int(r['tick']) in TICKS}
    if len(ret)!=288*len(TICKS):
        raise ValueError("incomplete poses")
    return ret


def run(folder, model, side, partial, poses, fixed, shader, original, out):
    name=f"stock_{PROFILES[model]}_tyre_{'r' if side>0 else 'l'}.p35"
    v,f=mesh(folder/name)
    p=v[:,:3]
    used=np.unique(f)
    ref=normals(p,f)
    valid=np.linalg.norm(ref,axis=1)>1.e-6
    lugs=tread_mask(v,f,np.arange(len(p))) if model==17 else None
    tread=(np.linalg.norm(p[:,[0,2]],axis=1)>26.01)&(abs(p[:,1])<8.45)
    group=np.where(tread,1,0)
    if lugs is not None:
        group[lugs]=2
    chosen=[used[group[used]==k] for k in range(3)]
    for key, r in poses.items():
        if key[1:3]!=(model,side) or key[-1]!=partial:
            continue
        s,w,h,drop,rim = (r[k] for k in ("scale","width","height","drop","flange"))
        dims=np.array([s,w,s])
        metric=np.array([s*w,s*s,s*w])**2
        up=np.array([r["ux"],r["uy"],r["uz"]])
        if r["weight"]<.25:
            raise ValueError("unexpected weight")
        if any(r[k]!=fixed[key][k] for k in ("ux","uy","uz","nx","ny","nz","weight","tear","drop","reach")):
            raise ValueError(("physics changed",key))
        plane=np.array([r["nx"],r["ny"],r["nz"]])
        tear=r["tear"]
        if not (abs(tear-.61212)<1.e-6 if partial else tear==1.):
            raise ValueError(("tear changed",key))
        angles=[-unit(up[[0,2]]),-unit(plane[[0,2]])]
        # The original material predates the retained depth of the road tread.
        def shape(axis, road):
            return p+offset(p,drop,tear,0.,side,rim,axis.copy(),True,r["shift"],r["angle"],r["arc"],
                            heel=True,road_tread=road)
        states=[("base",h,r["weight"]),("loss",fixed[key]["height"],0.),("fixed",fixed[key]["height"],r["weight"])]
        turns0=None
        unseated=None
        for phase,height,weight in states:
            q=shape(angles[int(weight>0.)], model==3 and phase!='base')
            expected=seated(p,q,plane,height,drop,rim,side,weight,lugs=lugs,first_down=angles[int(weight>0.)],
                            heel=phase!="base",free_lugs=phase!="base",samara=model==3 and not partial,tear=tear)
            cpd=[drop,tear,0.,side,rim,r["shift"],r["angle"],r["arc"],*([0.]*12),*plane,height,weight,
                 float(model==17),1.]
            result=(original if phase=="base" else shader)(v,cpd,up)
            delta=10.*np.linalg.norm((expected-result)*dims,axis=1)
            diffs=[delta[indices].max(initial=0.) for indices in chosen]
            low=10.*(result[used]@plane+height).min()
            cpu=10.*(expected[used]@plane+height).min()
            area=normals(result*dims,f)
            turns=valid&(((normals(result,f)*ref)@metric)<0.)
            cpu_turns=valid&(((normals(expected,f)*ref)@metric)<0.)
            if phase=="base":
                turns0=turns
            elif phase=="loss":
                unseated=result
            aperture=max(50.*np.linalg.norm(area[turns],axis=1),default=0.)
            worst=used[np.argmax(delta[used])]
            step=(10.*np.linalg.norm((result[used]-unseated[used])*dims,axis=1).max() if phase=="fixed" else 0.)
            wpo=10.*np.linalg.norm((result[used]-p[used])*dims,axis=1).max()
            out.writerow((*key,phase,r["grade"],r["cross"],weight,10.*(height-r["reach"]),
                          low,cpu,abs(low-cpu),wpo,turns.sum(),cpu_turns.sum(),(turns&~turns0).sum(),
                          aperture,delta[worst],worst,group[worst],*diffs,step))



def landings(folder, model, side, trace, shader, out):
    name=f"stock_{PROFILES[model]}_tyre_{'r' if side>0 else 'l'}.p35"
    v,f=mesh(folder/name)
    p=v[:,:3]
    used=np.unique(f)
    ref=normals(p,f)
    valid=np.linalg.norm(ref,axis=1)>1.e-6
    lugs=tread_mask(v,f,np.arange(len(p))) if model==17 else None
    count=0
    for old,r in zip(trace,trace[1:]):
        if (model,side)!=(r['id'],r['side']) or old['support']>=0. or r['support']<0.:
            continue
        if any(old[k]!=r[k] for k in ('id','side','wet','grade','cross','hz')) or r['tick']-old['tick']!=120/r['hz']:
            raise ValueError(('bad contact interval',old,r))
        count+=1
        for a in (old,r):
            s,w,height,drop,rim,weight=(a[k] for k in ('scale','width','height','drop','flange','weight'))
            dims=np.array([s,w,s])
            metric=np.array([s*w,s*s,s*w])**2
            up=np.array([a[k] for k in ('ux','uy','uz')])
            plane=np.array([a[k] for k in ('nx','ny','nz')])
            panel=[a[k] for k in ('c20','c21','c22','c23')]
            blend=weight+(1.-weight)*smooth(0.,.25,weight)
            axis=-unit((1.-blend)*unit(up[[0,2]])+blend*unit(plane[[0,2]]))
            rebound=a.get('rebound',0.)
            if not 0.<=rebound<=1. or (weight and rebound):
                raise ValueError(('unexpected free tyre response',a))
            q=p+offset(p,drop,1.,0.,side,rim,axis.copy(),True,a['shift'],a['angle'],a['arc'],
                       heel=True,rebound=rebound,road_tread=model==3)
            expected=seated(p,q,plane,height,drop*(1.-rebound),rim,side,weight,lugs=lugs,
                            first_down=axis,heel=True,samara=model==3,tear=1.)
            cpd=[drop,1.,0.,side,rim,a['shift'],a['angle'],a['arc'],*([0.]*12),
                 *panel,weight,float(model==17),1.,rebound]
            result=shader(v,cpd,up)
            switch=0.
            if a is old:
                released=result
            if not weight:
                cpd[20:24]=[0.]*4
                if not np.array_equal(result,shader(v,cpd,up)):
                    raise ValueError(('stale CPD',a))
            else:
                # Separate the CPD24 change on the same pose from the spin between frames.
                cpd[24]=0.
                free=shader(v,cpd,up)
                switch=10.*np.linalg.norm((result[used]-free[used])*dims,axis=1).max()
            step=10.*np.linalg.norm((result[used]-released[used])*dims,axis=1).max()
            delta=10.*np.linalg.norm((expected-result)*dims,axis=1)
            low=10.*(result[used]@plane+height).min()
            cpu=10.*(expected[used]@plane+height).min()
            turns=valid&(((normals(result,f)*ref)@metric)<0.)
            wpo=10.*np.linalg.norm((result[used]-p[used])*dims,axis=1).max()
            row=(model,side,int(a['wet']),int(a['hz']),100.*a['grade'],100.*a['cross'],int(a['tick']),weight,
                 low,abs(low-cpu),delta[used].max(),turns.sum(),wpo,step,switch)
            out.writerow(row)
            # The boundary is the first step with suspension load. A
            # visual contact may now precede it, even at maximum droop.
            area = np.linalg.norm(normals(result*dims,f)[turns],axis=1).max(initial=0.)*50.
            if (not np.isfinite(row).all() or row[9]>.001 or row[10]>.1 or wpo>120. or
                (a is r and (not weight or turns.any())) or (weight and (area>.001 or low < -4.77))):
                raise ValueError(('landing mismatch',row))
    if count!=18:
        raise ValueError(('incomplete landings',count))


def report(root,ticks):
    with (root/'contact.csv').open() as fp:
        data=[{k:float(v) if k!='phase' else v for k,v in r.items()} for r in csv.DictReader(fp)]
    if len(data)!=288*len(ticks)*3:
        raise ValueError('incomplete shader results')
    for row in data:
        if (not all(np.isfinite(v) for k,v in row.items() if k!='phase') or
            row['err_mm']>.1 or row['height_err_mm']>.001 or row['wpo_mm']>120.):
            raise ValueError(('shader mismatch',row))
    metrics=('low_mm','height_err_mm','wpo_mm','turns','added','max_turned_mm2','sidewall_err_mm',
             'tread_err_mm','lug_err_mm','restore_mm')
    with (root/'Summary.csv').open('w') as stream:
        out=csv.writer(stream,lineterminator='\n')
        out.writerow(('id','partial','phase','poses','turned_poses','cpu_shader_turncount_mismatch',
                      'poses_new_turns',*metrics))
        for model in (3,17):
            for partial in (0,1):
                for phase in ('base','loss','fixed'):
                    group=[r for r in data if (r['id'],r['partial'],r['phase'])==(model,partial,phase)]
                    if len(group)!=72*len(ticks):
                        raise ValueError(('missing cases',model,partial,phase))
                    values=[(min if k=='low_mm' else max)(r[k] for r in group) for k in metrics]
                    out.writerow((model,partial,phase,len(group),sum(bool(r['turns']) for r in group),
                                  sum(r['turns']!=r['cpu_turns'] for r in group),
                                  sum(bool(r['added']) for r in group),*values))
    for phase in ('base','loss','fixed'):
        group=[r for r in data if r['phase']==phase]
        print(phase,len(group),'poses, low mm',min(r['low_mm'] for r in group),
              'turned poses',sum(bool(r['turns']) for r in group),
              'newly turned poses',sum(bool(r['added']) for r in group))
    # The true crossfall can turn a few small faces even with a corrected hub.
    # Keep the counts in the report. Do not infer watertightness from a normal.
    before=[r for r in data if r['phase']=='base']
    after=[r for r in data if r['phase']=='fixed']
    if (min(r['low_mm'] for r in after)<min(r['low_mm'] for r in before) or
        sum(r['turns'] for r in after)>sum(r['turns'] for r in before)):
        raise ValueError('overall contact regression')
    if any(r['low_mm'] < -4.77 or r['cpu_turns'] or r['added'] or r['max_turned_mm2']>.04
           for r in after):
        raise ValueError('unexpected penetration or face rotation under load')


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path,help='BankCapture output')
    cli.add_argument('partial',type=Path,help='check_partial_contact output')
    cli.add_argument('full',type=Path,help='check_tyre_onset output')
    cli.add_argument('--before-material',required=True,type=Path,help='baseline make_materials.py')
    cli.add_argument('--dxc',default='dxc')
    cli.add_argument('--landings-only',action='store_true')
    cli.add_argument('--quick',action='store_true',help='use only tick 22 on the six mapped roads')
    args=cli.parse_args()
    with (args.root/'guard.csv').open() as fp:
        trace=[{k:float(v) for k,v in r.items()} for r in csv.DictReader(fp)]
    with ExitStack() as st:
        shader=dispatch(st,compile_contact(args.dxc,Path('Content/Python/make_materials.py')),65536)
        with (args.root/'Landing.csv').open('w') as stream:
            out=csv.writer(stream,lineterminator='\n')
            out.writerow(('id','side','wet','hz','grade_pct','cross_pct','tick','weight','low_mm',
                          'height_err_mm','err_mm','turns','wpo_mm','delta_wpo_mm','contact_only_mm'))
            for model in (17,3):
                for side in (1,-1):
                    landings(args.full/'cut',model,side,trace,shader,out)
        if args.landings_only:
            return
        before=read(args.root/'poses.csv')
        after=read(args.root/'fixed.csv')
        ticks=(22,) if args.quick else TICKS
        before={key:r for key,r in before.items() if key[5] in ticks}
        original=dispatch(st,compile_contact(args.dxc,args.before_material),65536)
        with (args.root/'contact.csv').open('w') as stream:
            out=csv.writer(stream,lineterminator='\n')
            out.writerow((*KEY,'phase','grade','cross','weight','rim_mm','low_mm','cpu_mm','height_err_mm',
                          'wpo_mm','turns','cpu_turns','added','max_turned_mm2','err_mm','vertex','region',
                          'sidewall_err_mm','tread_err_mm','lug_err_mm','restore_mm'))
            for model in (17,3):
                for side in (1,-1):
                    for partial,folder in ((1,args.partial),(0,args.full/'cut')):
                        run(folder,model,side,partial,before,after,shader,original,out)
                        stream.flush()
    report(args.root,ticks)


if __name__=='__main__':
    main()
