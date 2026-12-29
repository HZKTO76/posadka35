"""Final MI_Fence UV and role checks on two P35M exports.
The float16 control is a diagnostic. This is not Nanite or UE.
"""
import argparse
from pathlib import Path
import numpy as np

from FenceProfile import section
from NorthPlants import write,check


def determinant(p):
    a,b = np.moveaxis(p[:,1:]-p[:,:1],1,0)
    return a[:,0]*b[:,1]-a[:,1]*b[:,0]


def inspect(path):
    v,c,f = section(path)
    check((c[f,3]==c[f[:,0],3,None]).all(),'mixed shader role')
    matrix = v[:,6:8]
    for role in (255,128,64,32):
        ids = c[:,3]==role
        uv = matrix[ids]
        tint = c[ids,:3]
        check(len(uv) and len(tint)>0,'missing role')
        if role==64:
            check((tint==184).all(),'screw tint')
        if role==32:
            check((tint==8).all(),'EPDM tint')
        triangles = f[ids[f[:,0]]]
        ideal = determinant(matrix[triangles])
        half = determinant(matrix[triangles].astype(np.float16).astype(float))
        clipped = 0 if role==255 else int(((uv[:,1]<.32)|(uv[:,1]>.53)).sum())
        flat = (ideal==0.).sum()
        check(not flat,'full precision UV collapse')
        yield [path.stem,role,len(triangles),tint.min(),tint.max(),uv[:,0].min(),uv[:,0].max(),
               uv[:,1].min(),uv[:,1].max(),clipped,flat,(half==0.).sum(),(half*ideal<0.).sum()]


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--out',type=Path,default=Path('Saved/FenceMetal/FenceUV.csv'))
    opt = cli.parse_args()
    rows = [r for n in (15,34) for r in inspect(opt.folder/'After'/f'detail_{n}.p35')]
    write(opt.out,'mesh role triangles tint_min tint_max u_min u_max v_min v_max outside_neutral '
                  'flat_f32 flat_f16 reversed_f16',rows)
    print('outside neutral, f32 collapsed, test f16 collapsed, reversed',np.sum([r[-4:] for r in rows],axis=0))
    check(not any(any(r[-4:]) for r in rows),'review trim UV or UV16 precision')
