"""Independent P35H v2 for Utug from the wedding witness in kros.

From unreal/: python Content/Python/Utug/UtugBake.py
Reads the project's original compressed character and maps, never hero.rig.
"""
import argparse
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory

import numpy as np

HERE = Path(__file__).resolve()
PROJECT = HERE.parents[3]
sys.path.insert(0, str(HERE.parents[1] / 'Kasper'))
import KasperBake as rig
import KasperBody
import KasperGroom
import KasperHead
import KasperSpecs
import UtugLids
import UtugEyes
import UtugPortrait
import UtugSkin
import UtugTailor

SOURCES = ['utug.json', 'utug_cine.json'] + [
    f'utug{suffix}.webp' for suffix in ('c', 'n', '_fc', '_fn', '_fr', '_hc')]


def tuxedo(path, cut):
    # In the original LOD0 three points at the shirt placket have rounded
    # to the same Y and Z. Restore the middle sample by one 1/8000 m step.
    # Keep the next absolute coordinate and every index, weight and UV.
    data = json.loads(path.read_bytes())
    if data[0]['n'] != 21522 or data[0]['ps'] != 8000:
        raise ValueError('Unexpected Utug suit')
    tri = np.cumsum(data[18]).reshape(-1, 3)
    xyz = np.cumsum(data[1:4], axis=1).T
    if not np.array_equal(tri[14995], [8840, 8842, 8843]) or not np.array_equal(
            xyz[tri[14995]], [[-9,11510,789],[-15,11510,789],[-19,11510,789]]):
        raise ValueError('Check the placket on this version of the suit')
    data[2][8842] += 1
    data[2][8843] -= 1
    body = KasperBody._body(data, cut)
    UtugTailor.fit(body)
    body['colors'] = np.zeros((len(body['positions']), 4), dtype='u1')
    body['colors'][:, 0] = np.array([128, 230, 102, 133, 13, 143, 242])[body['kind']]
    body['colors'][:, 3] = 255
    return body


def frames(eyes):
    # Optional narrow smoke lenses. P35H v2 requires a populated seventh
    # section even for a character who appears bare-faced in the episode.
    y = 1000.*eyes['centers'][:, 1].mean()
    frame = (6, 5, 6, 68)
    wire = KasperSpecs._wire
    bridge = KasperSpecs._spline([[-10,y+3,169], [0,y+5,172], [10,y+3,169]], 10)
    yield 'bridge', *wire(bridge, 1.9, 2.4, [0, 1, 0], frame)
    phi = np.arange(80)*np.pi/40
    curve = lambda a: np.sign(a)*np.abs(a)**.48
    x = 26.5*curve(np.cos(phi))
    b = 12.8*curve(np.sin(phi))
    for side in (-1, 1):
        def rim(t, depth):
            xx = 35.+t*x
            return np.column_stack((side*xx, y+t*b+.045*t*x, 169.6-.0037*xx**2+depth))
        yield 'rim', *wire(rim(1.,0.), 2.55, 1.75, [0,0,1], frame, True)
        shell = np.stack([rim(k,d) for k,d in ((.32,.95),(.75,.61),(1.,.4),(1.,-.7),(.75,-.5),(.32,-.15))])
        yield 'lens', *KasperSpecs._surface(shell, (4, 4, 6, 22),
                                             [rim(0.,1.)[0],rim(0.,-.1)[0]])
        temple = KasperSpecs._spline([[60,y+5,156], [68,y+5,152], [74,y+5,115],
                                     [77,y+5,77], [78,y-4,52], [78,y-22,34]], 8)
        yield 'temple', *wire(temple*[side,1,1], 3.7, 2.2, [0,1,0], frame)


def crop(head):
    # Three segments per tuft. More roots with thinner ends keep the
    # short silhouette and avoid the coarse spikes of the wide ribbons.
    layer = KasperGroom.build(head, 'scalp', scalp_stride=3,
                              profile=(.238, .83, .20, .035, .064, .80, 3))
    p = layer['positions']
    n = layer['normals']
    tri = layer['triangles']
    a,b,c = p[tri].astype(float).transpose(1,0,2)
    normal = rig.unit(np.cross(b-a,c-a))
    dot = (normal[:,None]*n[tri]).sum(2)
    # Keep the soft scalp normals except where they face away from
    # a twisted ribbon. Use the common normal of each incident fan.
    bad = np.unique(tri[dot < .065])
    if len(bad):
        total = np.zeros_like(n,dtype=float)
        np.add.at(total, tri.ravel(), np.repeat(normal, 3, axis=0))
        n[bad] = rig.unit(total[bad])
    if ((normal[:,None]*n[tri]).sum(2) <= 0.).any():
        raise ValueError('Folded scalp ribbon')
    return layer


def assemble(src, smile=.45):
    # Keep the slight resting squint from the Utug cine profile. Use
    # the character's own blendshapes for the asymmetric smile.
    face = src/'utug_cine.json'
    controls = dict(squintL=.20, squintR=.17, browDnL=.10, browDnR=.11, smileL=smile, smileR=.86*smile)
    head = KasperHead.decode(face, controls)
    head, lid = UtugLids.fit(head)
    head, lid = UtugPortrait.sculpt(head), UtugPortrait.sculpt(lid)
    jaw = UtugPortrait.sculpt(KasperHead.decode(face, dict(controls, jaw=.28)))
    head, lid = UtugPortrait.lip_seal(head, lid, jaw)
    body = tuxedo(src/'utug.json', float(head['cut'][0]))
    shade = KasperGroom.scalp_mask(head)
    ao = (.06+.94*head['ao']/255.)[:, None]**np.array([.72, 1.05, 1.18])
    ao = UtugPortrait.complexion(head, ao)
    head['colors'] = np.rint(255*np.column_stack((ao*(1-.66*shade[:, None]), 1-.88*shade))).astype('u1')
    globe = UtugEyes.build(head['eyes'])
    lashes, closed = UtugLids.lash_pair(head, lid, globe)
    # Guide lengths and root positions come from Utug. Width is in mm.
    hair = rig.merge([crop(head),
                      KasperGroom.build(head, 'brow', profile=(.070, .83, .05, .03, .06, .85, 2)),
                      KasperGroom.build(head, 'beard', profile=(.019*2.1, .79,.14,.06,.09,.7,1))])
    parts = [body, head, lashes, globe, hair, rig.mouth(head),
             KasperSpecs.assemble(frames(head['eyes']))]
    keys = {'Face':lid, 'Lashes':closed}
    raw = bytearray(struct.pack('<4sII', b'P35H', 2, len(parts)))
    raw.extend(head['eyes']['centers'].astype('<f4').tobytes())
    info = {}
    for name, part in zip(rig.SECTIONS, parts, strict=True):
        payload, info[name] = rig.pack(name, part, keys.get(name))
        raw.extend(payload)
    return raw, info, head


def bake(src, out):
    source = {name:rig.digest(src/name) for name in SOURCES}
    payload, info, head = assemble(src)
    out.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=out) as folder:
        stage = Path(folder)
        rig.textures(src, stage/'utug', head, True, None, character='utug')
        UtugSkin.finish(head, stage/'utug')
        (stage/'runtime').mkdir()
        (stage/'runtime/utug.rig').write_bytes(payload)
        names = [f'utug/{name}.png' for name in ('body', 'body_n', 'face', 'face_n', 'face_r')]
        names.append('runtime/utug.rig')
        report = dict(source=source, sections=info, output={n:rig.digest(stage/n) for n in names})
        # Publish the receipt last so a partial update cannot validate a mixed set.
        receipt = dict(character='kros/utug', portrait=2, output=report['output'],
                       baker=rig.digest(HERE), tailor=rig.digest(HERE.with_name('UtugTailor.py')))
        (stage/'utug/kros.json').write_text(json.dumps(receipt), encoding='utf-8')
        for name in [*names, 'utug/kros.json']:
            (out/name).parent.mkdir(exist_ok=True)
            (stage/name).replace(out/name)
    return report


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--src', type=Path, default=PROJECT.parent/'ppl')
    cli.add_argument('--out', type=Path, default=PROJECT/'Content/PosadkaData')
    args = cli.parse_args()
    print(json.dumps(bake(args.src, args.out), indent=2))
