"""Check the unloaded Niva MT correction against the C++ reference on both P35M cuts.
Run from unreal/ with the d2b691c material as the reference:
python3 -B Tests/FreeLug.py "$onset" "$before" --dxc "$DXC" > FreeLug.csv
"""
import argparse
from contextlib import ExitStack
import csv
import ctypes
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np
from TornContact import mesh, offset, seated, tread_mask
from TyreDispatch import compile_contact, dispatch


def reference(directory):
    target = Path(directory)/'FreeLug.so'
    subprocess.run(['g++','-O2','-std=c++20','-Wall','-Wextra','-Wshadow','-Werror','-pedantic',
                    '-fPIC','-shared',str(Path(__file__).with_suffix('.cpp')),'-o',str(target)],check=True)
    check = ctypes.CDLL(str(target)).FreeLug
    array = np.ctypeslib.ndpointer(dtype=np.float64,flags='C_CONTIGUOUS')
    check.argtypes = [array,array,ctypes.c_size_t,array,*([ctypes.c_double]*3),ctypes.c_bool,array]
    check.restype = None
    return check


def check_side(directory, side, shaders, cpu, writer):
    sign = 'l' if side<0 else 'r'
    v,f = mesh(directory/f'stock_niva_trail_tyre_{sign}.p35')
    data = np.ascontiguousarray(v,dtype=np.float64)
    if data.shape[1]!=8:
        raise ValueError('Unexpected P35M vertex layout')
    mask = tread_mask(v,f,np.arange(len(v)))
    p = data[:,:3]
    dims = np.array([11./9.,1.,11./9.])
    drop = 8.629620552062988
    before,after = shaders
    for label,depth,weight,sag,trail in [
            ('air',-2.,0.,drop,True),('touch',.01,.975,drop,True),('light',.10,.975,drop,True),
            ('loaded',.65,.975,drop,True),('restored',-2.,0.,0.,True),('plain',-2.,0.,drop,False)]:
        tear = float(sag>0.)
        max_error = max_total = change = prior = 0.
        for i in range(8):
            a = 2.*np.pi*(i+.1)/8.
            up = np.array([np.sin(a)*np.cos(.012),np.sin(.012),np.cos(a)*np.cos(.012)])
            plane = up*dims
            height = (28.48-sag)*np.hypot(plane[0],plane[2])+10.23*abs(plane[1])-depth
            axis = -up[[0,2]]/np.cos(.012)
            cpd = [sag,tear,0.,side,19.1,*([0.]*15),*plane,height,weight,float(trail),1.]
            first = before(v,cpd,up)
            last = after(v,cpd,up)
            if not np.isfinite(last).all() or not np.array_equal(first[~mask],last[~mask]):
                raise ValueError(('non-lug change or invalid coordinates',side,label,i))
            if not weight:
                cpd[20:24] = [0.]*4
                if not np.array_equal(after(v,cpd,up),last):
                    raise ValueError(('stale plane dependence',side,label,i))
            q = p+offset(p,sag,tear,0.,side,19.1,axis.copy(),True,0.,0.,0.,heel=True)
            delta = np.zeros_like(q)
            cpu(data,q,len(v),axis,sag,depth,weight,trail,delta)
            expected = seated(p,q,plane,height,sag,19.1,side,weight,
                              lugs=mask if trail else None,first_down=axis,heel=True)
            diff = last-first
            change = max(change,10.*np.linalg.norm(diff*dims,axis=1).max())
            max_error = max(max_error,10.*np.linalg.norm((diff-delta)*dims,axis=1).max())
            # Python uses double precision for the embossed cut, while the shader
            # grid interpolation uses float. Bound that pre-existing discrepancy
            # separately and require sub-micron agreement on the new correction.
            prior = max(prior,10.*np.linalg.norm((first-(expected-delta))*dims,axis=1).max())
            max_total = max(max_total,10.*np.linalg.norm((last-expected)*dims,axis=1).max())
        writer.writerow([sign,label,8,len(v),change,max_error,prior,max_total])
        active = trail and sag>0. and depth<.2
        if (change>0.)!=active or change>.40 or max_error>.001 or max_total>min(.05,prior+.001):
            raise ValueError(('MT reference mismatch',sign,label,change,max_error,max_total))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('onset',type=Path)
    cli.add_argument('before',type=Path)
    cli.add_argument('--after',type=Path,default=Path('Content/Python/make_materials.py'))
    cli.add_argument('--dxc',default='dxc')
    args = cli.parse_args()
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('side case poses vertices delta_mm cxx_error_mm prior_error_mm python_error_mm'.split())
    with ExitStack() as stack:
        cpu = reference(stack.enter_context(tempfile.TemporaryDirectory()))
        shaders = [dispatch(stack,compile_contact(args.dxc,path),65536) for path in (args.before,args.after)]
        for side in (-1,1):
            check_side(args.onset/'cut',side,shaders,cpu,writer)


if __name__=='__main__':
    main()
