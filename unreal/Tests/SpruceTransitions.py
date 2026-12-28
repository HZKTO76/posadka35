"""Orthographic LOD comparison with the same source alpha, scale and view on both sides.
Run from unreal/: python3 -B Tests/SpruceTransitions.py Saved/Spruce Saved/Spruce/Checks
Requires SpruceSilhouette.py, NumPy, SciPy and Pillow. No UE rendering or texture compression.
ScreenSize is approximated by the LOD0 bounding sphere diameter in units of viewport height.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt

from SpruceSilhouette import raster, read
from SpruceBudget import screens


def circle(layers):
    v = np.vstack([p for p,_,_ in layers])
    center = (v.min(0)+v.max(0))*.5
    return np.linalg.norm(v-center,axis=1).max()


def visible(layers,direction,shape,step,alpha,cut):
    leaves = raster(layers[1],direction,shape,step,alpha,cut)
    return (leaves>0)|(raster(layers[0],direction,shape,step)>0),leaves


def compare(a,b):
    # Distances to the closest covered cell in the opposite projection.
    # Both directions contribute to the p99 for changed pixels only.
    lost,gained = a&~b,b&~a
    union = (a|b).sum()
    changed = (a^b).sum()
    distances = np.r_[distance_transform_edt(~b)[lost],distance_transform_edt(~a)[gained]]
    if not a.any() or not b.any():
        raise ValueError('empty projection')
    return [int(a.sum()),int(b.sum()),float(b.sum())/a.sum()-1.,1.-float(changed)/union,
            float(lost.sum())/a.sum(),float(gained.sum())/a.sum(),
            float(np.count_nonzero(distances>1.5))/union,
            float(np.quantile(distances,.99)) if changed else 0.,
            float(np.max(distances)) if changed else 0.]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('folder',type=Path,help='contains Near, Mid and Far directories')
    ap.add_argument('out',type=Path)
    ap.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    ap.add_argument('--angles',type=int,default=8)
    ap.add_argument('--height',type=int,default=1440)
    mid,far = screens()
    ap.add_argument('--mid',type=float,default=mid)
    ap.add_argument('--far',type=float,default=far)
    ap.add_argument('--cut',type=float,default=.33)
    ap.add_argument('--min-iou',type=float,default=0.,help='optional per-view threshold')
    ap.add_argument('--max-area-delta',type=float,default=1.,help='optional per-view fractional limit')
    ap.add_argument('--max-away',type=float,default=1.,help='optional per-view bound for changes beyond one pixel neighbourhood')
    opt = ap.parse_args()
    if not (2<=opt.angles<=90 and 120<=opt.height<=4320 and .01<=opt.far<opt.mid<=1. and 0.<opt.cut<1.):
        raise ValueError('review sampling parameters')
    world = json.loads((opt.data/'materials.json').read_bytes())
    leaf = world[62]
    if leaf['type']!='Cutout' or leaf['opacity']!=1. or leaf.get('canopy'):
        raise ValueError('review material settings')
    alpha = np.array(Image.open(opt.data/'textures'/(leaf['base']+'.png')).getchannel('A'),float)
    opt.out.mkdir(exist_ok=True,parents=True)
    details = []
    summary = []
    errors = []
    for model in (8,9,10):
        assets = {kind:list(read(opt.folder/kind/f'nature_{model}.p35'))
                  for kind in ('Near','Mid','Far')}
        v = np.vstack([p for layer in assets.values() for p,_,_ in layer])
        diameter = 2.*circle(assets['Near'])
        for name,base,target,factor in [('Near-Mid','Near','Mid',opt.mid),('Mid-Far','Mid','Far',opt.far)]:
            step = diameter/(factor*opt.height)
            # Same ground line, trunk origin and horizontal scale for all LODs.
            h = int(np.ceil(v[:,2].max()/step))+2
            w = 2*int(np.ceil(np.linalg.norm(v[:,:2],axis=1).max()/step))+4
            scores = []
            for k in range(opt.angles):
                angle = k*np.pi/opt.angles
                d = np.array([np.cos(angle),np.sin(angle)])
                a,leaves_a = visible(assets[base],d,(h,w),step,alpha,opt.cut)
                b,leaves_b = visible(assets[target],d,(h,w),step,alpha,opt.cut)
                values = compare(a,b)
                if values[3]<opt.min_iou or abs(values[2])>opt.max_area_delta or values[6]>opt.max_away:
                    errors.append((name,model,np.degrees(angle)))
                details.append([name,model,opt.height,factor,np.degrees(angle),diameter,step,*values,
                                int(leaves_a.sum()),int(leaves_b.sum())])
                scores.append(values)
            _,_,area,iou,_,_,away,p99,peak = np.asarray(scores).T
            summary.append([name,model,opt.height,factor,np.mean(area),np.max(abs(area)),np.mean(iou),
                            np.min(iou),np.max(away),np.max(p99),np.max(peak)])
            print(f'{model} {name} limit {factor:.3f}, IoU mean/min {np.mean(iou):.4f}/{np.min(iou):.4f}, '
                  f'max |area| {np.max(abs(area)):.2%}, max >1.5px {np.max(away):.2%}, '
                  f'max p99 {np.max(p99):.2f}px')
    cols = 'transition model height screen_size '
    per_view = (cols+'degrees diameter_m step_m_per_px before_px after_px area_delta iou lost_before '
                'gained_before changed_gt_1p5px_union p99_changed_px max_changed_px leaf_sum_a leaf_sum_b')
    aggregate = (cols+'mean_area_delta max_abs_area_delta mean_iou min_iou '
                 'max_changed_gt_1p5px_union max_p99_changed_px max_changed_px')
    for file,header,rows in [('LODViews',per_view,details),('LODSummary',aggregate,summary)]:
        with (opt.out/(file+'.csv')).open('w',newline='',encoding='utf-8') as stream:
            writer = csv.writer(stream,lineterminator='\n')
            writer.writerow(header.split())
            writer.writerows(rows)
    if errors:
        raise ValueError('review LOD changes at '+str(errors))


if __name__=='__main__':
    main()
