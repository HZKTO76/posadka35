"""Verify the five paired exports, all touched sections, and the Blender source fingerprints.
Run in unreal/ after the StationTruss export. All byte counts are pre-cook P35M.
Geography © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from NorthPlants import check, read, write

# Folder, required city/detail changes versus previous step, total triangles.
STAGES = [
    ('Before', None, (), (), 114281),
    ('Platform', 'Line/Deck', (3,5,18), (), 116901),
    ('Sleepers', 'Line/Ties', (), (4,), 137949),
    ('Rails', 'Line/Joint', (11,), (2,), 175877),
    ('Wires', 'Wires/After', (), (3,), 190757),
    ('Trusses', 'Truss/After', (), (3,), 205457),
]


def main(args):
    pairs=json.loads(args.pairs.read_bytes())
    previous={}
    rows=[]
    for label,folder,city,detail,target in STAGES:
        total=0
        for name,expected in (('city_39',city),('detail_39',detail)):
            path=(args.root/folder if folder else args.before)/(name+'.p35')
            parts=list(read(path))
            data=path.read_bytes()
            vertices=sum(len(v)//36 for _,v,_ in parts)
            triangles=sum(len(i)//12 for _,_,i in parts)
            check(len(data)==12+12*len(parts)+36*vertices+12*triangles, path)
            digest=sha256(data).hexdigest()
            if name in previous:
                old=previous[name]
                changed=tuple(i for i,q in enumerate(parts) if i>=len(old) or old[i]!=q)
                check(len(parts)>=len(old) and changed==expected,(name,label,changed))
            if label in ('Before','Trusses'):
                ref=pairs['before' if label=='Before' else 'after'][name]
                check(digest==ref['sha256'] and triangles==ref['triangles'] and ref['instances']==1,
                      ('stale preview',name,label))
            previous[name]=parts
            total+=triangles
            rows.append([label,name,len(parts),vertices,triangles,len(data),
                         ' '.join(map(str,expected)),digest])
        check(total==target,(label,total))
        print(label,total,'triangles',sum(row[5] for row in rows[-2:]),'bytes')
    maps=pairs['after']['city_39']['platform_maps']
    for kind in ('Base','Normal','Runs'):
        path=Path('Content/Python/Platform')/('Platform'+kind+'.png')
        check(sha256(path.read_bytes()).hexdigest()==maps[kind],('stale map',kind))
    check(pairs['triangles_after']-pairs['triangles']==STAGES[-1][-1]-STAGES[0][-1],'other mesh')
    write(args.out,'stage tile sections vertices triangles bytes changed_sections sha256',rows)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--before',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    cli.add_argument('--root',type=Path,default=Path('Saved/Platform'))
    cli.add_argument('--pairs',type=Path,default=Path('Docs/Handoff/Kharovsk/StationTruss/Pairs.json'))
    cli.add_argument('--out',type=Path,default=Path('Saved/Platform/Truss/Cost.csv'))
    main(cli.parse_args())
