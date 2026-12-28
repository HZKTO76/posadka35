"""Cross-check a published Blender run against the two P35M profiles."""
from pathlib import Path
import csv
import hashlib
import json
import sys

run,rims,out=map(Path,sys.argv[1:4])
meta=json.loads((out/'poses.json').read_text())
assert meta["width"]==768 and meta["samples"]==28 and meta["blender"]=="4.3.2"
assert len(meta["measures"])==4
for name,expected in meta["hashes"].items():
    path = (Path(name) if name.startswith('Tests/') else (rims if 'rim2_' in name else run/'cut')/name
            if name.endswith(".p35") else run/name)
    if hashlib.sha256(path.read_bytes()).hexdigest()!=expected:
        raise ValueError(path)
with (out/'depth.csv').open('w') as target:
    writer=csv.writer(target,lineterminator='\n')
    writer.writerow('model,state,hit,tick,camber,side,wet,weight,depth_mm,slice_mm,dent_mm'.split(','))
    for model in (3,17):
        rows=[r for r in meta["measures"] if r["model"]==model]
        except_keys={'state','wpo','minimum_mm','slice_y_cm','slice_min_mm'}
        assert len(rows)==2 and all(rows[0][k]==rows[1][k] for k in rows[0] if k not in except_keys)
        for r in rows:
            assert r['tick']==25 and r['hit']==24 and r['side']==1 and r['wet']==0 and r['camber']==20
            writer.writerow([model,r['state'],24,25,.20,1,0,round(r['wpo'],6),round(-r['minimum_mm'],6),
                             round(-r['slice_min_mm'],6),round(r['dent_mm'],6)])
            for view in ['wheel','section']:
                data=(out/f"{model}-{view}-{r['state']}.png").read_bytes()
                assert data[:8]==b'\x89PNG\r\n\x1a\n' and int.from_bytes(data[16:20],'big')==768
        assert rows[0]['minimum_mm']<rows[1]['minimum_mm']<0.
for view in ['Wheel','Section']:
    data=(out/f"{view}.jpg").read_bytes()
    assert data[:2]==b'\xff\xd8' and data[-2:]==b'\xff\xd9'
print((out/'depth.csv').read_text())
