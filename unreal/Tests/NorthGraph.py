"""From unreal/ with Python 3.10+, after RestoreData. No input files are changed.
Checks the in-memory axis against the existing road ends and the OSM controls.
Map sources © OpenStreetMap contributors, ODbL 1.0.
"""
from collections import defaultdict
import csv
import json
import math
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT/'Content/PosadkaData'


def check(valid, message):
    if not valid:
        raise ValueError(message)


def distance(point, line):
    x,y = point
    def part(a,b):
        u,v = b[0]-a[0],b[1]-a[1]
        t = min(1.,max(0.,((x-a[0])*u+(y-a[1])*v)/(u*u+v*v)))
        return math.hypot(x-a[0]-u*t,y-a[1]-v*t)
    return min(part(a,b) for a,b in zip(line,line[1:]))


def components(edges):
    adjacent = defaultdict(set)
    for a,b,*_ in edges:
        adjacent[a].add(b)
        adjacent[b].add(a)
    todo = set(adjacent)
    result = []
    while todo:
        reached = {todo.pop()}
        front = list(reached)
        while front:
            fresh = adjacent[front.pop()] - reached
            reached.update(fresh)
            front.extend(fresh)
        result.append(reached)
        todo -= reached
    return result


def test():
    roads = json.loads((DATA/'runtime/world.json').read_bytes())['roads']
    osm = json.loads((DATA/'osm.json').read_bytes())
    text = [str(len(roads))]
    for r in roads:
        text.append(str(len(r)))
        text.extend(f'{x} {y}' for x,y in r)
    with TemporaryDirectory() as tmp:
        dom = Path(tmp)/'Dom'
        dom.mkdir()
        (dom/'JsonObject.h').write_bytes(Path(__file__).with_name('NorthGraphJson.inl').read_bytes())
        (dom/'JsonValue.h').write_text('#include "JsonObject.h"\n',encoding='utf-8')
        exe = Path(tmp)/'NorthGraph.exe'
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                        '-Wshadow','-pedantic','-I'+tmp,'-I'+str(ROOT/'Source/Posadka35'),
                        str(Path(__file__).with_suffix('.cpp')),'-o',str(exe)],check=True)
        out = subprocess.check_output([str(exe)],input='\n'.join(text),text=True).splitlines()
    curve = [tuple(map(float,line.split()[1:])) for line in out if line.startswith('map ')]
    axis = [tuple(map(float,line.split()[1:])) for line in out if line.startswith('axis ')]
    check(len(axis)==1001 and len(curve)==49,'unexpected curve size')
    graph = osm['E']
    check(len(graph)==len(roads)==299 and graph[151][:2]==[85,205] and graph[229][:2]==[206,207],
          'stale road endpoints')
    for node,index,endpoint,join in ((205,151,-1,0),(206,229,0,-1)):
        e,s = osm['N'][node][:2]
        check(math.dist((s,-e),curve[join])<1.e-8 and
              math.dist(roads[index][endpoint],tuple(100.*a for a in curve[join]))<1.e-6,
              'missing join')
    original = components(graph)
    revised = components([*graph,(205,206)])
    check(len(original)==4 and len(revised)==3,'component count')
    check(not any({85,207}<=c for c in original) and any({85,207}<=c for c in revised),'route 85 to 207')
    length = sum(math.dist(p,q) for p,q in zip(curve,curve[1:]))
    delta = max(distance(p[:2],curve) for p in axis)
    check(abs(axis[-1][2]-length)<.002 and delta<.004,'map chord error')
    with (ROOT/'Docs/Handoff/Kharovsk/Extent/Line.csv').open(encoding='utf-8') as stream:
        control = [(float(r['x_m']),float(r['y_m'])) for r in csv.DictReader(stream)
                   if r['osm_way']=='696479752']
    check(len(control)==4,'OSM control count')
    shift = [distance(p,[a[:2] for a in axis]) for p in control]
    check(max(shift)<1.7 and max(shift[::3])<.04,'OSM controls')
    print('Runtime map append, 299 unchanged lines, 16 mismatch/retry checks, 1001 curve probes')
    print('Components',sorted(map(len,original)),'to',sorted(map(len,revised)))
    print('Linked road indices 151 -> 299 -> 229, node sequence 85 -> 205 -> 206 -> 207')
    print(f'Axis {axis[-1][2]:.6f} m, map {length:.6f} m, worst chord deviation {delta*1000:.3f} mm')
    print('OSM controls to rounded axis in metres', *(f'{v:.4f}' for v in shift))
    print('Standalone JSON adapter. UE, physical collisions and traffic.bin are not simulated here.')


if __name__=='__main__':
    test()
