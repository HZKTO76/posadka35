"""Check the Mir canopy, three door headers, sign support and road views.
Use project P35M, static opaque city/detail faces and the two road-20 eyes.
OpenStreetMap contributors, ODbL 1.0. No claims about surveyed sign positions.
"""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
from NorthPlants import DATA,check,parts,write
from PlaceMounts import read_sign,hit,crossing


def inspect(opt):
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    mats=json.loads((DATA/'materials.json').read_bytes())
    with opt.approaches.open(encoding='utf8') as f:
        eyes=[np.array([float(r[k+'_cm']) for k in 'XYZ'])*.01
              for r in csv.DictReader(f) if r['id']=='10' and r['road']=='20']
    check(np.asarray(eyes).shape==(2,3) and np.max(abs(np.asarray(eyes)-
          [[51.4733,-640.4867,1.7595],[51.0684,-621.5044,1.8693]]))<.001,'use baseline road-20 eyes')
    out=opt.out
    out.mkdir(exist_ok=True,parents=True)
    shift=np.asarray(world['tiles'][18]['center'])*.01
    start,x,n,width,height=read_sign(opt.before/'detail_18.p35',144,shift)
    end,x1,n1,w,h=read_sign(opt.sign,144,shift)
    up=np.array([0.,0.,1.])
    check(np.max(abs(end-start+.06*up))<1.e-6 and abs(width-5.70)+abs(height-.86)<1.e-5,'MI144 size and move')
    check(np.array_equal(x1,x) and np.array_equal(n1,n) and abs(w-width)+abs(h-height)<1.e-8,'MI144 orientation')
    lo=np.min([*eyes,start],axis=0)-[4.,4.,1.]
    hi=np.max([*eyes,start],axis=0)+[4.,4.,1.]
    meshes=[];tags=[];facade={}
    for j,tile in enumerate(world['tiles']):
        offset=np.asarray(tile['center'])*.01
        if max(abs(offset[:2]-start[:2]))>370:continue
        for name in (tile['mesh'],tile['deco']):
            if not name:continue
            base=opt.before if j==18 else DATA/'meshes'
            for mi,v,f in parts(base/(name+'.p35')):
                if mi==144 or mats[mi]['type']=='Glass':continue
                t=v[f]+offset
                if name=='city_4' and mi in (68,86):facade[mi]=t
                use=((t.min(1)<=hi)&(t.max(1)>=lo)).all(1)
                if use.any():
                    meshes.append(t[use]);tags.append(np.full(use.sum(),mi))
    obstacles=np.concatenate(meshes),np.concatenate(tags)
    # Local face coordinates at the old centre, metres along the sign, outwards and up.
    basis=np.stack([x,n,up],axis=1)
    wall=(facade[86]-start)@basis
    cap=(facade[68][278:280]-start)@basis
    lintel=wall[10:12]
    headers=wall[[16,17,24,25,32,33]]
    check(np.max(abs(lintel[:,:,1]+.08))<.0001 and
          np.min(lintel[:,:,0])<-width*.5 and np.max(lintel[:,:,0])>width*.5,'MI86 backing width')
    bottom,top=lintel[:,:,2].min(),lintel[:,:,2].max()
    check(np.max(abs(cap[:,:,2]-top))<.0001 and np.max(abs(headers[:,:,2]-bottom))<.0001 and
          cap[:,:,1].max()>.16 and cap[:,:,1].min()<-.08,'MI68 and three MI86 openings')
    check(abs(top-bottom-.88)<.0001,'available height')
    (material,v,f),=parts(opt.sign.with_name('MirMetal.p35'))
    check(material==71 and len(f)==370 and len(np.unique(f))==len(v)==836,'case geometry')
    tri=v[f]+shift
    cross=np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
    check(np.linalg.norm(cross,axis=1).min()>1.e-7,'collapsed face')
    section=(v+shift-end)@basis
    check(abs(section[:,2].max()-.434)<.00002 and abs(section[:,2].min()+.434)<.00002,'case height')
    clear=1000*np.array([top+.06-section[:,2].max(),section[:,2].min()-.06-bottom])
    check(np.max(abs(clear-6))<.1,'case fouls canopy or doors')
    pads=[]
    for a,b,c in np.unique(section.round(6),axis=0):
        if b>-.0799:continue
        pos=end+basis@np.array([a,b,c])
        mi,r=hit(pos+n*.01,-n*.05,obstacles)
        check(mi==86 and abs(r-.01)<.00003,'mount to wall')
        pads.append((a,c,(r-.01)*1000))
    check(len(pads)==20,'five mount ends')
    print('case clearances mm',clear,'pad error mm',np.max(np.abs(np.array(pads)[:,2])))
    write(out/'Mounts.csv','across_m up_m gap_mm',pads)
    metal=tri,np.full(len(tri),71)
    gaps=[];views=[];rays=[]
    for stage,pos,top_mm,door_mm,supported in [('Before',start,-50,70,18),('After',end,10,10,27)]:
        dz=pos[2]-start[2]
        clear=1000*np.array([top-dz-height*.5,dz-height*.5-bottom])
        check(np.max(abs(clear-[top_mm,door_mm]))<.1,'canopy or door clearance')
        cross=crossing(pos,x,n,width,height,facade[68])
        check((stage=='Before')==(cross is not None),'intersection with MI68')
        probes=[(u,v) for u in np.linspace(-.47,.47,9) for v in (-.45,0.,.45)]
        corners=[(u,v) for u in (-.5,.5) for v in (-.5,.5)]
        support=[]
        for u,v in probes+corners:
            origin=pos+u*width*x+v*height*up
            mi,r=hit(origin,-3.*n,obstacles)
            support.append(mi==86 and abs(r-.08)<.0001)
            rays.append((stage,round(u,4),v,mi,round(1000*r,4)))
        check(sum(support[:27])==supported and (stage=='Before' or all(support)),'wall contact pattern')
        gaps.append((stage,*np.round(clear,4),sum(support[:27]),sum(support[27:])))
        print('MI68 and MI86 clearances in mm, backing of 27 + 4 corners',*gaps[-1])
        for view,eye in zip('AB',eyes):
            # Include top and bottom edges. The central ray should always see the sign.
            samples=[hit(eye,pos+u*width*x+v*height*up-eye,obstacles)
                     for u in np.linspace(-.5,.5,21) for v in np.linspace(-.5,.5,11)]
            obstructed=[mi for mi,r in samples if mi]
            check(samples[len(samples)//2][0]==0 and
                  ((stage=='Before' and set(obstructed)=={68}) or
                   (stage=='After' and not obstructed)),'road view')
            if stage=='After':
                # 5 mm inside each edge. The outer line meets the folded seam.
                for u in np.linspace(-width*.5+.005,width*.5-.005,21):
                    for v in np.linspace(-height*.5+.005,height*.5-.005,11):
                        check(not hit(eye,pos+u*x+v*up-eye,metal)[0],'case obscures label')
            delta=pos-eye
            pitch=np.degrees(np.arctan2(delta[2],np.linalg.norm(delta[:2])))
            views.append((stage,view,*eye,round(pitch,4),len(samples),len(obstructed),' '.join(map(str,sorted(set(obstructed))))))
            print('road 20',*views[-1])
    write(out/'Contacts.csv','stage width_fraction height_fraction first_MI gap_mm',rays)
    write(out/'Clearances.csv','stage canopy_mm doors_mm MI86_of_27 corners_of_4',gaps)
    write(out/'Views.csv','stage view eye_x_m eye_y_m eye_z_m pitch_deg samples blocked first_MI',views)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--approaches',type=Path,default=Path('Docs/Handoff/Kharovsk/Places/Approaches.csv'))
    p.add_argument('--before',type=Path,default=Path('Saved/Cab/Mechanism'))
    p.add_argument('--sign',type=Path,default=Path('Saved/Mir/After/MI144.p35'))
    p.add_argument('--out',type=Path,default=Path('Saved/Mir/Report'))
    inspect(p.parse_args())
