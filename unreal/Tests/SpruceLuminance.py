"""Compare forced LOD stills at constant camera and exposure.
4x4 box averaging for residual cycles noise. All differences are sRGB, 8-bit.
This is an image comparison, not an estimate of in-game temporal transition.
"""
from pathlib import Path
from PIL import Image
import numpy as np
import json,sys
d=Path(sys.argv[1])
x0,y0,x1,y1=json.loads((d/'Pairs.json').read_bytes())['level_crop_px']
x1-= (x1-x0)%4
y1-= (y1-y0)%4
pictures=[]
for folder in ('','Mid','Far'):
    arr=np.asarray(Image.open(d/folder/'After_stand.jpg').convert('L'),float)[y0:y1,x0:x1]
    pictures.append(arr.reshape(arr.shape[0]//4,4,arr.shape[1]//4,4).mean((1,3)))
print('crop',x0,y0,x1,y1,'// 4',pictures[0].shape)
for i,(a,b) in enumerate(zip(pictures,pictures[1:])):
    diff=np.abs(a-b)
    print(i,i+1,'abs mean',diff.mean(),'P95',np.percentile(diff,95),'>32 %.2f%%'%(100.*(diff>32).mean()))
