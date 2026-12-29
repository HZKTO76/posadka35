"""Audit yard locations after TreeYard.py with the same flags.
Uses CPU P35M static contacts, not visibility from a UE camera.
"""
import csv
import json
from pathlib import Path
import numpy as np
from ForestCells import catalog, resolved, grid
from TreeYard import baseline, YARD, replay
from TreeStream import residual
from TreeRoofs import roofscan, DATA, files, check, write, configure

def key(row):
    return int(row['tile']),row['name'],int(row['instance'])

def readcsv(path):
    with path.open(encoding='utf-8') as f:
        return list(csv.DictReader(f))

def selection(row):
    if int(row['exposed_vertical_hits']) and row['type']=='Surface':
        return 'vertical'
    if int(row['exposed_vertical_hits']) and row['mi']=='80':
        return 'cutout'
    if float(row['max_above_ground_m'])>3.0 and row['mi']=='85':
        return 'overhead'
    return None

def classify(rows):
    result = {}
    for row in rows:
        tag = selection(row)
        if tag:
            check(result.setdefault(key(row),tag)==tag,'ambiguous tree')
    return result

def main():
    opt = configure()
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    trees,old = baseline(world,opt)
    scene = list(files(opt,world))
    keys = {(tile,'nature_'+str(kind),index) for tile,kind,index in YARD}
    indices = {t[:3]:i for i,t in enumerate(trees) if t[:3] in keys}
    moves = readcsv(opt.out/'YardMoves.csv')
    check(set(indices)==set(map(key,moves))==keys and len(moves)==13,'unexpected move list')
    ids = list(indices.values())
    xyz = old.copy()
    for row in moves:
        i = indices[key(row)]
        check(np.max(abs(old[i]-.01*np.array([float(row['old_'+s+'_cm']) for s in 'xyz'])))<1.e-7,'old coordinates')
        xyz[i] = .01*np.array([float(row['new_'+s+'_cm']) for s in 'xyz'])
    actual = replay(opt,trees,ids,old,xyz)
    check(not roofscan(opt,scene,trees,actual),'remaining roof contact')
    print('50,901 stems after yard fixes, no roof contacts')
    residual(scene,opt,trees,old,())
    (opt.out/'TreeResidual.csv').replace(opt.out/'YardBefore.csv')
    residual(scene,opt,trees,actual,ids)
    (opt.out/'TreeResidual.csv').replace(opt.out/'YardAfter.csv')
    before = readcsv(opt.out/'YardBefore.csv')
    after = readcsv(opt.out/'YardAfter.csv')
    matched = classify(before)
    check(set(matched)==keys and not classify(after),'yard coverage')
    check([r for r in before if key(r) not in keys]==after,'unexpected unrelated changes')
    tags = ('vertical','cutout','overhead')
    counts = [list(matched.values()).count(t) for t in tags]
    check(counts==[9,3,1],'wrong number of yard contacts')
    selected = []
    for target,tag in sorted(matched.items()):
        subset = [r for r in before if key(r)==target and selection(r)]
        selected.append([*target,tag,' '.join(r['mi'] for r in subset),
                         sum(int(r['hits']) for r in subset),
                         sum(int(r['exposed_vertical_hits']) for r in subset),
                         max(float(r['max_above_ground_m']) for r in subset),0])
    write(opt.out/'YardTargets.csv','tile name instance class materials hits exposed_vertical_hits '
          'high_m after_hits',selected)
    print('matched',dict(zip(tags,counts)),'after 0, all remaining rows identical')
    # Verify integration separately; permit using the script on the parent revision.
    # Recover the yard-stage mask before the three subsequent fence adjustments.
    if 'PosadkaTreeFence' in Path('Source/Posadka35/PosadkaForest.h').read_text(encoding='utf-8'):
        from FenceBranches import positions as fence_positions
        _,runtime,_,_,_ = fence_positions()
    else:
        runtime = list(resolved(list(catalog())))
    locations = {(s.tile,'nature_'+str(s.species),s.index):[s.x,s.y,s.z] for s in runtime}
    positions = .01*np.array([locations[world['tiles'][j]['deco'] or f'tile_{j}',name,i]
                       for j,name,i,*_ in trees])
    if 'PosadkaTreeYard' not in Path('Source/Posadka35/PosadkaForest.h').read_text(encoding='utf-8'):
        check(np.max(abs(positions-old))<1.e-7,'pre-yard baseline drift')
        print('Only the standalone header checked, PosadkaForest has not been updated yet')
    else:
        from PIL import Image
        check(np.max(abs(positions-actual))<1.e-7,'PosadkaForest mismatch')
        raw,_ = grid(runtime)
        with Image.open(opt.out/'t_tree_cells.png') as mask:
            check(mask.tobytes()==raw,'forest grid mismatch')
        print('Integrated PosadkaForest matched every location and the forest texture')

if __name__=='__main__':
    main()
