"""Run from unreal/ with Tests on PYTHONPATH and the DXC/Vulkan fixture of DispatchGrade.
python3 -B Tests/PatchSwitch.py Saved/Partial.xxxxxx Saved/Onset.xxxxxx <flex> <dxc>
Replay a synthetic 10% grade and synthetic activation, contact loss, fallback and repair buffers.
No UE runtime. CPD values are injected here, not read from a UPrimitiveComponent.
"""
from contextlib import ExitStack
import csv
from pathlib import Path
import sys
import numpy as np
from PartialGrade import PROFILES, mesh, offset, seated, smooth, tread_mask, unit
from TyreDispatch import compile_contact, dispatch


def replay(root, cuts, flex, model, full, shader, out):
    name = f"stock_{PROFILES[model]}_tyre_l.p35"
    path = cuts/name
    v,f = mesh(path)
    alpha = np.frombuffer(path.read_bytes(),dtype=np.uint8,count=36*len(v),offset=24).reshape(-1,36)[:,35]
    if set(alpha.tolist()) != {250,251,255}:
        raise ValueError("cord/lip/stamp missing")
    with (root/("after.csv" if full else "poses.csv")).open() as fp:
        r, = [{k:float(a) for k,a in row.items()} for row in csv.DictReader(fp)
              if tuple(int(row[k]) for k in ("id","side","wet","camber","tick"))==(model,-1,0,10,179 if full else 82)]
    p = v[:,:3]
    used = np.unique(f)
    lugs = tread_mask(v,f,np.arange(len(p))) if model==17 else None
    n = np.array([r["nx"],r["axis"],r["nz"]])
    dims = np.array([r["scale"],r["width"],r["scale"]])
    plane = n*dims
    vertical = unit(n+.1*unit(np.array([n[2],0.,-n[0]])))
    road,gravity = -unit(plane[[0,2]]),-unit(vertical[[0,2]])
    h,drop,rim = (r[k] for k in ("height","drop","flange"))
    tear = 1. if full else r["tear"]
    observed = {}
    for heel in (True,False):
        for phase,weight in (("before",0.),("low",.10),("threshold",.25),("loaded",r["weight"]),("cleared",0.)):
            cpd = [drop,tear,0.,-1.,rim,r["shift"],r["angle"],r["arc"],*([0.]*12),
                   *plane,h,weight,float(model==17),float(heel)]
            if phase=="before":
                cpd[20:24]=[0.]*4
            result = shader(v,cpd,vertical)
            observed[heel,phase] = result
            blend = weight+(1.-weight)*float(smooth(0.,.25,weight)) if heel else weight
            axis = unit((1.-blend)*gravity + blend*road)
            q = p+offset(p,drop,tear,0.,-1.,rim,axis.copy(),True,r["shift"],r["angle"],r["arc"],heel=heel,road_tread=model==3)
            ref = seated(p,q,plane,h,drop,rim,-1.,weight,lugs=lugs,first_down=axis, heel=heel,samara=model==3 and full,tear=tear)
            err = 10.*np.linalg.norm((ref-result)*dims,axis=1)
            change = 10.*np.linalg.norm((observed[True,phase]-result)*dims,axis=1)
            out.writerow([model,int(full),int(heel),phase,weight,
                          *[err[used[alpha[used]==a]].max() for a in (250,251,255)],
                          change[used].max(),10.*(result[used]@plane+h).min()])
            if err[used].max()>.1:
                raise ValueError((model,full,phase,err.max()))
        if not np.array_equal(observed[heel,'before'],observed[heel,'cleared']):
            raise ValueError("stale plane affects cleared WPO")
    if np.array_equal(observed[True,'low'],observed[False,'low']):
        raise ValueError("missing heel input")
    if full and not np.array_equal(observed[True,'before'],observed[False,'before']):
        raise ValueError("partial relief still applied to a full tear")
    original,_ = mesh(flex/name)
    repaired = [0.,0.,0.,-1.,rim]+[0.]*22
    if not np.array_equal(original[:,:3],shader(original,repaired,vertical)):
        raise ValueError("repaired tyre moved")


def main():
    partial,onset,flex,dxc = map(Path,sys.argv[1:])
    out = csv.writer(sys.stdout,lineterminator="\n")
    out.writerow("id full heel phase weight cord_err_mm lip_err_mm rubber_err_mm flag_delta_mm low_mm".split())
    with ExitStack() as stack:
        shader = dispatch(stack,compile_contact(str(dxc),Path("Content/Python/make_materials.py")),65536)
        for model in (3,17):
            replay(partial,partial,flex,model,False,shader,out)
            replay(onset,onset/"cut",flex,model,True,shader,out)


if __name__=="__main__":
    main()
