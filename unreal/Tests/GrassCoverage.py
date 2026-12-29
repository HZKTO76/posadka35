"""C++ export vs full source P35F. No UE. Map data © OpenStreetMap contributors, ODbL 1.0."""
from pathlib import Path
import argparse
import json
import subprocess
from NorthPlants import check
import numpy as np
from scipy.spatial import cKDTree

cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('folder',type=Path)
cli.add_argument('--axis',type=Path,default=Path('Saved/North/NorthPlants'))
opt=cli.parse_args()
d=opt.folder
axis=np.array([line.split() for line in subprocess.check_output([opt.axis],input='',text=True).splitlines()[:3401]],float)
check(axis.shape==(3401,2),'axis export')
station=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(axis,axis=0),axis=1))]
base,final=[np.array(json.loads((d/(stage+'.json')).read_bytes())) for stage in ('Before','After')]
before=cKDTree(base[:,:2]).query(axis)[0]
after=cKDTree(final[:,:2]).query(axis)[0]
dt=np.dtype([('i','<i2'),('j','<i2'),('cells','u1',(16,16,6))])
# The local clip includes the full 35 m search range around every sample.
check(np.all(axis.min(0)-35.>np.array([-104,-82])*16.) and
      np.all(axis.max(0)+35.<np.array([-93,-70])*16.),'review source window')
src=np.fromfile('Content/PosadkaData/runtime/flora.bin',dtype=dt,offset=12)
local=src[(src['i']>=-104)&(src['i']<=-94)&(src['j']>=-82)&(src['j']<=-71)]
k,y,x=np.where(local['cells'][:,:,:,4]!=0)
wx=local['i'][k]*16+x+local['cells'][k,y,x,0]/256.
wy=local['j'][k]*16+y+local['cells'][k,y,x,1]/256.
exact=cKDTree(np.column_stack([wx,wy])).query(axis)[0]
print('max diff from all P35F',np.max(abs(exact-before)))
extra=np.array(sorted(set(map(tuple,final))-set(map(tuple,base))))
check(len(extra)==len(final)-len(base)==687,'replaced original plants')
check(len(np.unique(np.floor(extra[:,:2]),axis=0))==len(extra),'duplicate cell')
check(np.max(abs(exact-before))<1.e-5 and exact.max()<35. and exact.min()>17.,'original coverage')
check(after.max()<5.70 and after.min()>4.65,'road coverage')
lateral=np.linalg.norm(np.diff(axis,axis=0),axis=1).max()/2
for status,x in [('before',exact),('after',after)]:
 print(status,len(x),np.percentile(x,[0,50,95,100]),'half-step',lateral)
np.savetxt(d/'GrassCoverage.csv',np.column_stack([station,axis,exact,after]),delimiter=',',header='station_m,x_m,y_m,before_m,after_m',comments='',fmt='%.6f')
