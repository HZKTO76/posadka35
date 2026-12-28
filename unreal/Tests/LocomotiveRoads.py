"""Compare CityWalls contacts with both final station and Kch4 corrections active."""
from collections import Counter
from pathlib import Path
import argparse

from CityWalls import scan
from KharovskPoints import sections
from KharovskScale import calibration
from KharovskStation import check


def run(root, station, porches, mechanism):
    world = calibration()[-1]
    tiles = {t['mesh']:t for t in world['tiles'] if t.get('mesh')}
    check(len(tiles)==221 and len(world['roads'])==299 and (porches/'city_96.p35').exists(),
          'review map')
    def contacts(stage):
        def source(tile):
            name = tile['mesh']
            if name=='city_18':
                return sections(tile,root/stage)
            if name=='city_39':
                return sections(tile,station)
            return sections(tile,porches if (porches/(name+'.p35')).exists() else None)
        # Removing the duplicate house compacts indices on tile 18.
        # Compare the full triangle attributes relevant to CityWalls.
        parts = {s:(mi,v,f) for s,mi,v,f in source(tiles['city_18'])}
        def key(face):
            name,s,mi,i = face
            if name!='city_18':
                return face
            material,v,f = parts[s]
            check(material==mi,'changed section')
            return name,s,mi,tuple(tuple(v[k]) for k in f[i])
        return Counter((key(wall),key(road),a,b) for wall,road,a,b in scan(tiles,source))
    a,b = contacts('Before'),contacts('Mechanism' if mechanism else 'After')
    check(sum(a.values())==2475 and a==b, ('changed CityWalls contacts',len(a-b),len(b-a)))
    print('221 tiles, 299 roads,',sum(a.values()),'unchanged contact pairs')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path)
    cli.add_argument('station',type=Path)
    cli.add_argument('porches',type=Path)
    cli.add_argument('--mechanism',action='store_true')
    args=cli.parse_args()
    run(args.root,args.station,args.porches,args.mechanism)
