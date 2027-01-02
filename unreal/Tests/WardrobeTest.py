"""From unreal/: python Tests/WardrobeTest.py Content/PosadkaData [--utug other/PosadkaData]"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import tempfile

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path('Content/Python/Wardrobe').resolve()))
import WardrobeBake as ward


def verify_wrist(cloth, faces):
    """Both short sleeves. After UV welding every edge bordering a wrist has two sides."""
    p = cloth['p']
    keep = ((np.abs(p[:, 0]) > .09) & (p[:, 1] > .80) & (p[:, 1] < .90)
            & np.isin(cloth['joint'][:, 0], (6, 7, 10, 11)))
    _, unique, ids = np.unique(p, axis=0, return_index=True, return_inverse=True)
    ids = ids.reshape(-1)
    # A duplicated edge on the UV seam must follow the same bone transforms.
    welded = unique[ids]
    for field in ('joint', 'weight'):
        assert np.array_equal(cloth[field][keep], cloth[field][welded[keep]])
    tri = ids[faces]
    edges = np.vstack([tri[:, [0, 1]], tri[:, [1, 2]], tri[:, [2, 0]]])
    edges = edges[keep[unique[edges]].all(axis=1)]
    assert len(edges) > 100
    keys, counts = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    assert np.all(counts == 2)
    assert len(np.unique(edges, axis=0)) == 2*len(keys)
    # The 20-edge rings are UV boundaries only. Compare both sides even at
    # the texture wrap where the forearm has one extra vertex.
    for side in (-1, 1):
        on_hand = keep & (side*p[:, 0] > 0) & (np.arange(len(p)) < 3564)
        join = np.intersect1d(ids[on_hand], ids[3564:])
        assert len(join) == 20
        seam = np.isin(ids, join)
        assert np.allclose(cloth['n'][seam], cloth['n'][welded[seam]], atol=1e-5)


def verify(hero, witness, preview=None):
    with tempfile.TemporaryDirectory() as work:
        data = Path(work)
        # Exercise real generation while keeping the baked source and profile read-only.
        for entry in ('runtime/hero.rig','hero/body.png','hero/body_n.png'):
            (data/entry).parent.mkdir(exist_ok=True)
            (data/entry).write_bytes((hero/entry).read_bytes())
        ward.generate(data, witness)
        receipt = json.loads((data/'wardrobe/receipt.json').read_bytes())
        assert len(receipt['files']) == 18
        digests = set()
        for role in ward.STYLES:
            v, tri, color, normal = ward.source(hero if role == 'hero' else witness, role)
            for slot in (1, 2, 3):
                key = f'{role}_{slot}'
                for name in ('body.wear','body.png','body_n.png'):
                    entry = f'runtime/wardrobe/{key}.wear' if name.endswith('wear') else f'wardrobe/{key}/{name}'
                    raw = (data/entry).read_bytes()
                    if preview:
                        assert (preview/role/str(slot)/name).read_bytes() == raw, entry
                    digest = hashlib.sha256(raw).hexdigest()
                    assert digest == receipt['files'][entry]
                    if name != 'body_n.png':
                        assert digest not in digests
                        digests.add(digest)
                    if name.endswith('png'):
                        with Image.open(data/entry) as img:
                            assert img.size == (normal if name=='body_n.png' else color).size
                        continue
                    n, indices, blink = np.frombuffer(raw, '<u4', 3, offset=16)
                    cloth = np.frombuffer(raw, ward.VERTEX, int(n), 28)
                    faces = np.frombuffer(raw, '<i4', int(indices), 28+60*int(n)).reshape(-1,3)
                    assert not blink and len(raw)==28+60*int(n)+4*int(indices)
                    ward.check(cloth, faces)
                    if role == 'utug':
                        # The new P35H trouser binding must survive every outfit swap.
                        retained = v[np.r_[0:3564, 5658:6985, 14946:16782]]
                        np.testing.assert_array_equal(cloth[:len(retained)], retained)
                    if role == 'utug' and slot in (1, 2):
                        verify_wrist(cloth, faces)
                    a,b,c = cloth['p'][faces].astype(float).transpose(1,0,2)
                    assert (np.linalg.norm(np.cross(b-a,c-a),axis=1)>0).all()
                    assert len(np.unique(faces)) == len(cloth)
                    # When clothes change, the original sole geometry must stay in the rig.
                    sole = lambda arr: sorted(x.tobytes() for x in arr[arr['p'][:,1]<.125]['p'])
                    assert sole(v)==sole(cloth), key
        print('Six skinned outfits, six pairs of maps, all indices, weights, normals and shoe positions OK')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('--utug',type=Path)
    cli.add_argument('--preview',type=Path)
    args = cli.parse_args()
    verify(args.data,args.utug or args.data,args.preview)
