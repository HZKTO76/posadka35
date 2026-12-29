"""Rebuild the 2 MiB uncompressed screen-independent forest contact lookup.
From unreal/ after RestoreData: python3 -B Tests/ForestCells.py [--write]
No UE or third-party Python dependencies. Source map © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import collections
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

WORLD = Path('Content/PosadkaData/runtime/world.json')
ASSET = Path('Content/Python/Forest/t_tree_cells.png')
COLS, CELL, START = 512, 9., -2160.
WIDTH, HEIGHT = 1024, 512
HEADER = COLS*COLS
MAXIMUM = 6
SITE = struct.Struct('<HHHBB')
Tree = collections.namedtuple('Tree','tile species index x y z yaw scale')


def check(value,why):
    if not value:
        raise ValueError(why)


def catalog():
    world = json.loads(WORLD.read_bytes())
    for j,tile in enumerate(world['tiles']):
        # Foliage exists even on streaming tiles without a detail mesh.
        key = tile['deco'] or f'tile_{j}'
        for group in tile['foliage']:
            kind = int(group['mesh'].removeprefix('nature_'))
            if 5<=kind<=10:
                check(group['trunk'],'missing trunk')
                for i,inst in enumerate(group['instances']):
                    yield Tree(key,kind,i,*inst)


def resolved(data,before_pitch=False,before_walk=False,before_square=False,before_bank=False):
    text = ''.join(f'{int(s.tile=="detail_96")} {s.species} {s.x} {s.y} {s.z}\n' for s in data)
    with tempfile.TemporaryDirectory() as folder:
        exe = Path(folder)/'ForestSites.exe'
        subprocess.run([os.environ.get('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-Wshadow','-pedantic','-ISource/Posadka35','Tests/ForestSites.cpp','-o',exe],check=True)
        option = (['--before-pitch'] if before_pitch else ['--before-walk'] if before_walk
                  else ['--before-square'] if before_square else ['--before-bank'] if before_bank else [])
        lines = subprocess.check_output([exe]+option,input=text,text=True).splitlines()
    prior = -1
    for line in lines:
        i,x,y,z = line.split()
        i = int(i)
        check(prior<i<len(data),'order')
        prior = i
        yield data[i]._replace(x=float(x),y=float(y),z=float(z))


def pitch_keys(table):
    # Both the pre-pitch and current site exports are used in paired tests.
    if len(table)!=50878:
        return set()
    from PitchSurvey import excluded
    return {('detail_'+str(j),name,i) for j,name,i in excluded()}


def coordinates(path):
    """Positions in metres from this revision's ForestSites C++ export."""
    if not path:
        return {}
    with path.open(encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    out = {(r['tile'],'nature_'+r['species'],int(r['index'])):
           tuple(float(r[k])*.01 for k in 'xyz') for r in rows}
    check(len(out)==len(rows) and len(out) in (50901,50878),'incomplete site export or repeated key')
    original={(r.tile,'nature_'+str(r.species),r.index) for r in catalog()}
    original.difference_update({('detail_96','nature_6',0),('detail_96','nature_8',63),
                                ('detail_96','nature_9',80)})
    check(out.keys()==original-pitch_keys(out),'unexpected missing tree or wrong key')
    return out


def grid(trees):
    buckets = collections.defaultdict(list)
    for s in trees:
        # Quantise the absolute coordinates once before replicating a root
        # across cells. Relative representations then agree on the border.
        x,y = (round((p*.01-START)*4000) for p in (s.x,s.y))
        z = round(s.z*10)+32768
        scale = round(s.scale*100.)
        check(45<=scale<=160 and abs(scale*.01-s.scale)<1.e-6,'scale')
        reach = math.ceil(1.65*s.scale*4000)+2
        def touched(p):
            return range((p-reach)//36000,(p+reach)//36000+1)
        for j in touched(y):
            for i in touched(x):
                check(0<=i<COLS and 0<=j<COLS,'forest exceeds lookup area')
                dx,dy = x-36000*i+14000,y-36000*j+14000
                buckets[j*COLS+i].append(SITE.pack(dx,dy,z,scale,s.species))
    out = bytearray(b'\0\0\0\1'*(WIDTH*HEIGHT))
    used = 0
    for key,entries in sorted(buckets.items()):
        check(0<len(entries)<=MAXIMUM,'review lookup loop limit')
        struct.pack_into('<I',out,4*key,used|((1+len(entries))<<24))
        for site in entries:
            at = 4*HEADER+used*SITE.size
            check(at+SITE.size<=len(out),'lookup overflow')
            out[at:at+SITE.size] = site
            used += 1
    # No zero alpha. PNG importers sometimes fill RGB on transparent texels.
    check(min(out[3::4])>0,'transparent data texel')
    return out,collections.Counter(map(len,buckets.values()))


def png(raw,source):
    def chunk(tag,data):
        return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    rows = b''.join(b'\0'+raw[j:j+WIDTH*4] for j in range(0,len(raw),WIDTH*4))
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',WIDTH,HEIGHT,8,6,0,0,0))+
            chunk(b'tEXt',b'P35Forest\0'+source)+chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b''))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/Forest'))
    cli.add_argument('--write',action='store_true',help='update the tracked source PNG')
    prior=cli.add_mutually_exclusive_group()
    prior.add_argument('--before-walk',action='store_true',help='replay pitch clearance before six path movements')
    prior.add_argument('--before-pitch',action='store_true',help='replay the previous 48 movements without the pitch filter')
    prior.add_argument('--before-square',action='store_true',help='replay C3 before the ten square movements')
    prior.add_argument('--before-bank',action='store_true',help='replay the square before bank adjustments')
    args = cli.parse_args()
    historical=args.before_pitch or args.before_walk or args.before_square or args.before_bank
    check(not (historical and args.write),'cannot install the historical mask')
    all_sites = list(catalog())
    sites = list(resolved(all_sites,args.before_pitch,args.before_walk,args.before_square,args.before_bank))
    counts = collections.Counter(t.species for t in sites)
    dropped = {(t.tile,t.species,t.index) for t in all_sites}-{(t.tile,t.species,t.index) for t in sites}
    expected={('detail_96',6,0),('detail_96',8,63),('detail_96',9,80)}
    if not args.before_pitch:
        from PitchSurvey import excluded
        expected.update(('detail_'+str(j),int(name[7:]),idx) for j,name,idx in excluded() if 5<=int(name[7:])<=10)
    check(dropped==expected,'excluded trees')
    check((len(sites),sum(counts[k] for k in (8,9,10)))==
          ((50901,31862) if args.before_pitch else (50878,31857)),'review population')
    raw,hist = grid(sites)
    digest = hashlib.sha256(WORLD.read_bytes()).hexdigest().encode('ascii')
    packed = png(raw,digest)
    args.out.mkdir(exist_ok=True,parents=True)
    path = args.out/ASSET.name
    path.write_bytes(packed)
    if args.write:
        ASSET.parent.mkdir(parents=True,exist_ok=True)
        ASSET.write_bytes(packed)
    saved = packed if historical else ASSET.read_bytes()
    if args.before_bank:
        check(hashlib.sha256(raw).hexdigest()=='9004ec2c4eca743b89782d4d8128589f5f831cb0bc0354770f47839447b64ad1',
              'pre-bank tree lookup changed')
    elif args.before_square:
        check(hashlib.sha256(raw).hexdigest()=='8b127e26db28bf0e0d6cb98d2103c0e66443ef83f3d1b4b05b0c836e649f73f6',
              'pre-square tree lookup changed')
    elif args.before_walk:
        check(hashlib.sha256(raw).hexdigest()=='f0ade7cc27187d8fbde6c7b05538aa0ef9e95052dc9862ba1c2e67775870a04c',
              'pre-walkway tree lookup changed')
    elif args.before_pitch:
        check(hashlib.sha256(raw).hexdigest()=='f9aca2657135608cdd688e5bb55c2acdab4ddd4e755dc90532b2d21788db9ec6',
              'prior tree lookup changed')
    else:
        # Compare decompressed rows across different zlib versions.
        check(saved[:ASSET_OFFSET]==packed[:ASSET_OFFSET] and
              zlib.decompress(saved[ASSET_OFFSET+8:])==zlib.decompress(packed[ASSET_OFFSET+8:]),
              'rebuild tree lookup using --write')
    with (args.out/'Sites.csv').open('w',encoding='utf-8',newline='') as f:
        w = csv.writer(f,lineterminator='\n')
        w.writerow(Tree._fields)
        w.writerows(sites)
    coordinates(args.out/"Sites.csv")
    print('Retained trees',len(sites),'species',sorted(counts.items()))
    print('Nonempty cells by occupancy',sorted(hist.items()),'records',sum(k*v for k,v in hist.items()))
    print('RGBA8',len(raw),'bytes, source PNG',len(saved),'bytes, raw SHA256',hashlib.sha256(raw).hexdigest())


# PNG signature, IHDR, and one tEXt chunk.
ASSET_OFFSET = 8+25+12+len(b'P35Forest\0')+64

if __name__=='__main__':
    main()
