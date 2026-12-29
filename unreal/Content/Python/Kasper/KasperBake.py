"""Build a separate P35H v2 portrait from project assets. Run from unreal/.
Uses only Python, NumPy and Pillow, independently of the UE Python interpreter.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageOps

import KasperBody
import KasperEyes
import KasperGroom
import KasperHead
import KasperSpecs
import KasperSkin

VERTEX = np.dtype([('p', '<3f4'), ('n', '<3f4'), ('t', '<3f4'), ('sign', '<f4'),
                   ('uv', '<2f4'), ('colors', '4u1'), ('joints', '4u1'), ('weights', '4u1')])
KEY = np.dtype([('id', '<u4'), ('p', '<3f4'), ('n', '<3f4')])
SECTIONS = ('Body', 'Face', 'Lashes', 'Eyes', 'Hair', 'Teeth', 'Glasses')


def unit(v):
    m = np.linalg.norm(v, axis=1)
    if not np.all(np.isfinite(m) & (m > 1.e-13)):
        raise ValueError('Invalid normal or tangent')
    return v / m[:, None]


def mouth(head):
    result = []
    for part in head['solids'].values():
        p, tri = part['positions'], part['triangles']
        n = np.zeros_like(p, dtype='f8')
        a, b, c = p[tri].transpose(1, 0, 2)
        np.add.at(n, tri.ravel(), np.repeat(np.cross(b-a, c-a), 3, axis=0))
        joints = np.zeros((len(p), 4), dtype='u1')
        joints[:, 0] = 4
        result.append(dict(positions=p, normals=unit(n), uv=np.zeros((len(p), 2)),
                           triangles=tri, joints=joints, weights=(joints == 4).astype('u1')*255,
                           colors=np.column_stack((np.rint(part['colors']*.23), np.full(len(p), 89))).astype('u1')))
    return merge(result)


def merge(parts):
    keys = ('positions', 'normals', 'uv', 'colors', 'joints', 'weights')
    sizes = [len(x['positions']) for x in parts]
    offsets = np.cumsum([0]+sizes[:-1])
    triangles = np.concatenate([x['triangles']+i for x, i in zip(parts, offsets)])
    return dict(triangles=triangles, **{k: np.concatenate([x[k] for x in parts]) for k in keys})


def tangent_frame(layer, normal_map):
    n = layer['normals'].astype('f8')
    t = np.zeros_like(n)
    b = np.zeros_like(n)
    if normal_map:
        ids = layer['triangles']
        a, x, y = layer['positions'][ids].astype('f8').transpose(1, 0, 2)
        p, q = x-a, y-a
        # Some internal islands in the runtime atlas are clamped to its
        # border. Keep their native chart for the tangent differential.
        uv = layer['uv'][ids].astype('f8')
        def jacobian(c):
            d = c[:, 1:]-c[:, :1]
            u, v = d[:, 0].T
            r, s = d[:, 1].T
            return u, v, r, s, u*s-v*r
        u, v, r, s, det = jacobian(uv)
        bad = np.abs(det) < 1.e-14
        if np.any(bad):
            uv[bad] = layer['source_uv'][ids[bad]]
            u, v, r, s, det = jacobian(uv)
        if not np.all(np.abs(det) > 1.e-14):
            raise ValueError('Invalid UV chart')
        for dst, col in ((t, p*s[:, None]-q*v[:, None]), (b, q*u[:, None]-p*r[:, None])):
            np.add.at(dst, ids.ravel(), np.repeat(unit(col/det[:, None]), 3, axis=0))
    t -= n*np.sum(n*t, axis=1, keepdims=True)
    fallback = np.linalg.norm(t, axis=1) < 1.e-7
    t[fallback] = np.cross(np.eye(3)[np.abs(n[fallback]).argmin(axis=1)], n[fallback])
    t = unit(t)
    return t, np.where(np.sum(b*np.cross(n, t), axis=1) < 0, -1, 1)


def pack(name, part, closed=None, *, fit_lids=False):
    n = len(part['positions'])
    tri = np.asarray(part['triangles'], dtype='<i4')
    if not (0 < n <= 160000 and 0 < len(tri) <= 4*n and tri.min() >= 0 and tri.max() < n):
        raise ValueError(name+' geometry')
    vertices = np.zeros(n, dtype=VERTEX)
    vertices['p'], vertices['n'] = part['positions'], part['normals']
    vertices['t'], vertices['sign'] = tangent_frame(part, name in ('Body', 'Face'))
    for key in ('uv', 'colors', 'weights', 'joints'):
        vertices[key] = part[key]
    if not np.all(vertices['weights'].sum(axis=1) == 255):
        raise ValueError(name+' skin')
    if closed and not np.array_equal(tri, closed['triangles']):
        raise ValueError('Inconsistent eyelid topology')
    if fit_lids:
        import KasperLidFit
        vertices, tri, closed = KasperLidFit.fit(vertices, tri, closed, part['eyes']['centers'])
        n = len(vertices)
        if n > 160000:
            raise ValueError('Face too large after eyelid split')
    keys = np.zeros(0, dtype=KEY)
    if closed:
        dp = closed['positions']-vertices['p']
        dn = closed['normals']-vertices['n']
        ids = np.flatnonzero((dp != 0).any(axis=1) | (dn != 0).any(axis=1))
        keys = np.zeros(len(ids), dtype=KEY)
        keys['id'], keys['p'], keys['n'] = ids, dp[ids], dn[ids]
    raw = struct.pack('<III', n, tri.size, len(keys))+vertices.tobytes()+tri.tobytes()+keys.tobytes()
    return raw, dict(vertices=n, triangles=len(tri), blink=len(keys))


def textures(src, out, head, reference, garment, *, melange=False, ramen=False, character='kasper'):
    if character != 'kasper' and (not reference or melange or ramen):
        raise ValueError('Custom garments require the Kasper profile')
    # Match the two UV charts and the lower neck band of the P35H material.
    def read(suffix):
        with Image.open(src/(character+suffix+'.webp')) as image:
            return image.convert('RGBA')
    out.mkdir(exist_ok=True, parents=True)
    body = [read(key).convert('RGB') for key in ('c', 'n')]
    if not reference:
        import KasperCloth
        import KasperTrousers
        import KasperShirt
        import KasperDrape
        import KasperWebbing
        import KasperPouch
        body = KasperTrousers.twill(garment, *KasperCloth.jersey(*body))
        # Sample the cotton before lowering the front of the opening.
        # Its UVs carry the original relief through the new drape.
        cloth = dict(garment, positions=garment.get('cloth_positions', garment['positions']))
        body = KasperShirt.finish(cloth, *body, fitted_binding='cloth_positions' in garment)
        body = KasperDrape.finish(cloth, *body)
        if 'cloth_positions' in garment:
            import KasperTension
            body = KasperTension.finish(cloth, *body)
        if melange or ramen:
            import KasperMelange
            body = KasperMelange.finish(garment, *body)
        body = KasperSkin.finish(garment, *body)
        import KasperNailBed
        body = KasperNailBed.finish(garment, *body)
        if ramen:
            import KasperRamen
            import KasperPlaid
            body = KasperPlaid.finish(garment, *KasperRamen.finish(garment, *body))
            import KasperAbdomenSkin
            body = KasperAbdomenSkin.extend(*body)
        elif not melange:
            body = KasperWebbing.finish(garment, *body)
            body = KasperPouch.finish(garment, *body)
    for sheet, name in zip(body, ('body', 'body_n')):
        sheet.save(out/(name+'.png'))
    if melange or ramen:
        # Share the three skin maps and the original skin material.
        return
    x0, x1, y0, y1 = head['head_region']
    u0, u1, v0, v1 = head['face_region']
    fc = read('_fc')
    sheets = {}
    for key, name, w, base in [('_fc', 'face', 2048, None), ('_fn', 'face_n', 2048, '#8080ff'),
                                ('_fr', 'face_r', 1024, '#8fff00')]:
        h = 2*w
        top = 13*h//16
        atlas = Image.new('RGB', (w, h), base or '#000000')
        if base is None:
            atlas.paste(read('_hc').convert('RGB').resize((w, top)), (0, 0))
        tile = read(key).convert('RGB')
        x, y = w/(x1-x0), top/(y1-y0)
        size = (round((u1-u0)*x), round((v1-v0)*y))
        atlas.paste(tile.resize(size), (round((u0-x0)*x), round((v0-y0)*y)), fc.getchannel('A').resize(size))
        sheets[name] = atlas
        if not reference:
            continue
        patch = tile.crop(tuple(round(a*b) for a, b in zip((.492, .214, .660, .340), tile.size*2)))
        for i in range(6):
            for j in range(3):
                sub = ImageOps.mirror(patch) if i % 2 else patch
                if j % 2:
                    sub = ImageOps.flip(sub)
                th = (h-top)//3
                atlas.paste(sub.resize(((i+1)*w//6-i*w//6, th)), (i*w//6, top+j*th))
    if not reference:
        import KasperComplexion
        # Both outfits share the face atlas. Paint in the original bind
        # pose so that the lip pigment travels with the displaced UVs.
        surface = dict(head, positions=head.get('complexion_positions', head['positions']))
        KasperComplexion.finish(surface, list(sheets.values()))
    for name, atlas in sheets.items():
        atlas.save(out/(name+'.png'))


def fit_clothes(body, head, *, standing=False):
    import KasperStance
    import KasperCloth
    import KasperShoes
    import KasperTrousers
    import KasperRelax
    import KasperHands
    import KasperWrist
    import KasperShirt
    import KasperCollar
    import KasperHem
    import KasperDrape
    rest = body['positions']
    body = KasperCloth.refine(KasperStance.fit(body))
    body = KasperShoes.fit(KasperTrousers.fit(body))
    relaxed = KasperRelax.fit(body)
    body = KasperHands.fit(relaxed)
    body = KasperDrape.fit(KasperShirt.fit(body))
    body = KasperWrist.fit(KasperHem.fit(KasperCollar.fit(head, body)))
    if standing:
        # The sleeve and collar passes append geometry but preserve the
        # original hand indices. Keep both shapes until the seating split.
        fingers = KasperHands.fit(relaxed, hanging=True)
        ids = np.flatnonzero((relaxed['kind'] == 0) & (relaxed['positions'][:, 1] < .795))
        body['finger_ids'] = ids
        body['finger_pose'] = fingers['positions'][ids]
        body['finger_rest'] = rest
    return body


def _contour(decoded):
    import KasperContour
    import KasperComplexion
    return KasperComplexion.layout(KasperContour.fit(KasperHead.portrait(decoded)))


def _exterior(head, closed):
    import KasperCheeks
    import KasperChin
    import KasperCorner
    import KasperEar
    import KasperLip
    import KasperExpression
    import KasperSeal
    corrected = KasperSeal.fit(head) if closed else KasperCorner.fit(head)
    skin = KasperLip.fit(KasperEar.fit(corrected))
    return KasperChin.fit(KasperCheeks.fit(KasperExpression.fit(skin, closed)))


def _contact(head, closed):
    import KasperLining
    return KasperLining.fit(_exterior(head, closed))


def portrait(decoded):
    import KasperLids
    return _contact(KasperLids.fit(_contour(decoded)), False)


def _margins(head, blink):
    import KasperLids
    head = _contour(head)
    # Fit the closed margin first. The same corneal adjustment can then
    # be applied to both endpoints without pinching the halfway pose.
    lid = KasperEyes.close_lids(head, _contour(blink))
    return KasperLids.fit(head), KasperLids.fit(lid)


def expressions(path, reference=False):
    expression = {} if reference else {'smileL': .16, 'smileR': .13}
    head = KasperHead.decode(path, expression)
    blink = KasperHead.decode(path, dict(expression, blinkL=1., blinkR=1.))
    if reference:
        return head, KasperEyes.close_lids(head, blink)
    opened, closed = _margins(head, blink)
    import KasperExpression
    return KasperExpression.seat(_contact(opened, False), _contact(closed, True))


def groom(head, group, reference=False, *, follow_skin=False):
    layer = KasperGroom.build(head, group, refine=not reference, follow_skin=follow_skin)
    if reference:
        return layer
    import KasperPart
    import KasperBeard
    import KasperBrow
    fit = {'scalp': KasperPart.fit, 'beard': KasperBeard.fit, 'brow': KasperBrow.fit}
    layer = fit[group](head, layer)
    if group == 'scalp':
        import KasperSweep
        return KasperSweep.fit(head, layer)
    if group == 'beard':
        import KasperWhisker
        return KasperWhisker.fit(head, layer)
    return layer


def assemble(src, reference, *, melange=False, ramen=False):
    if ramen and (reference or melange):
        raise ValueError('Ramen requires its own fitted outfit')
    if melange and reference:
        raise ValueError('Select either the source portrait or the grey outfit')
    head, lid = expressions(src/'kasper_cine.json', reference)
    if not reference:
        import KasperAperture
        import KasperJaw
        # Let the collar, chain, beard and per-pose tangents follow the
        # final facial surface. Retain the original expression blend.
        head, lid = KasperJaw.fit(head, melange), KasperJaw.fit(lid, melange)
        head, lid = KasperAperture.fit(head, lid)
    bind = head
    if not reference and not melange:
        import KasperMidface
        head, lid = KasperMidface.fit(head), KasperMidface.fit(lid)
    follicles = head
    body = KasperBody.decode(src/'kasper.json', float(head['cut'][0]))
    if not reference:
        body = fit_clothes(body, head, standing=True)
        if melange or ramen:
            import KasperGather
            body = KasperGather.fit(body)
        else:
            import KasperNeckline
            import KasperTension
            head, lid = KasperNeckline.throat(head), KasperNeckline.throat(lid)
            body = KasperNeckline.collar(KasperTension.fit(body))
        import KasperProfile
        head, lid = KasperProfile.fit(head, melange), KasperProfile.fit(lid, melange)
        body = KasperSkin.layout(body)
    body['colors'] = np.zeros((len(body['positions']), 4), dtype='u1')
    body['colors'][:, 0] = np.array([128, 230, 102, 133, 13, 143, 242])[body['kind']]
    body['colors'][:, 3] = 255
    if melange or ramen:
        import KasperCloth
        # Roughness of grey cotton in the existing character material.
        # Smoothly grade from stretched cloth to the brushed collar.
        shirt = KasperCloth._shirt(body)
        _, y, z = body['positions'][shirt].T
        tension = KasperCloth._smooth(.08, .25, z)*KasperCloth._smooth(1.4, 1.28, y)
        body['colors'][shirt, 0] = np.rint(225.-19.*tension)
        if ramen:
            import KasperRamen
            body['colors'][shirt, 0] = KasperRamen.roughness(body['positions'][shirt]*1000.)
    shade = KasperGroom.scalp_mask(head)
    if melange:
        import KasperWisps
        shade = KasperWisps.shade(head, shade)
    elif not reference:
        import KasperForelock
        shade = KasperForelock.shade(head, shade)
    ao = (.06+.94*head['ao']/255.)[:, None]**np.array([.72, 1.05, 1.18])
    head['colors'] = np.rint(255*np.column_stack((ao*(1-.78*shade[:, None]), 1-.95*shade))).astype('u1')
    if reference:
        fringe, blink = KasperGroom.lash_pair(head, lid)
    else:
        import KasperLashes
        fringe, blink = KasperLashes.pair(head, lid)
    strands = []
    for group in ('scalp', 'brow', 'beard'):
        layer = groom(bind if group == 'beard' and not melange else head, group, reference)
        if melange and group in ('scalp', 'beard'):
            import KasperTrim
            layer = KasperTrim.fit(head, group, layer)
            if group == 'scalp':
                layer = KasperWisps.fit(head, layer)
        elif not reference and group == 'scalp':
            import KasperCrown
            # Style against the original guides, then fit the same roots
            # to the revised scalp before selecting the high-curvature hairs.
            crown = KasperCrown.fit(head)
            layer = KasperForelock.fit(head, layer, crown=crown)
            head, lid = crown, KasperCrown.fit(lid)
        elif not reference and group == 'beard':
            import KasperTuft
            import KasperGoatee
            layer = KasperGoatee.fit(bind, KasperTuft.fit(bind, layer))
            layer = KasperMidface.carry(bind, head, layer)
        if not reference and group == 'brow':
            import KasperBrowFibres
            layer = KasperBrowFibres.fit(head, layer)
        strands.append(layer)
    if not reference:
        import KasperStubble
        strands.append(KasperStubble.build(head, bind=follicles))
    hair = merge(strands)
    specs = KasperSpecs.build(head)
    details = mouth(head)
    clothed = body
    eyes = KasperEyes.build(head['eyes'])
    if not reference:
        # Keep the original garment as the source for cotton/skin maps
        # and for the independent sitting pose. Only the standing export
        # uses the open fingers and the new forearm line.
        import KasperHang
        clothed = KasperHang.fit(body)
        import KasperExpression
        import KasperCurb
        import KasperSling
        import KasperPouch
        import KasperIris
        eyes = KasperIris.fit(KasperExpression.tint(eyes, head['eyes']), head['eyes'])
        import KasperSclera
        eyes = KasperSclera.fit(eyes, head['eyes'])
        if not ramen:
            chain = KasperCurb.build(head, body, scooped=not melange)
            chain['uv'][:, 0] = -1.
        # Detail has no sampled maps. Reserve negative U for metals, retaining
        # vertex RGB for base colour and vertex alpha for roughness.
        for metal in (KasperSpecs.GOLD, KasperSpecs.SCREW):
            specs['uv'][np.all(specs['colors'] == metal, axis=1), 0] = -1.
        if ramen:
            import KasperBracelet
            details = merge([details, KasperBracelet.build(clothed)])
            # Keep the yarn passes on their original charts. Separate the
            # four turns only when packing and printing the new body.
            import KasperHemLift
            clothed = KasperHemLift.fit(KasperRamen.layout(clothed))
        elif melange:
            details = merge([details, chain])
        else:
            webbing = KasperSling.build(body)
            pouch, pull = KasperPouch.build(webbing)
            details = merge([details, chain, pull])
            clothed = merge([clothed, webbing, pouch])
        # Resolve the very tight lip folds after grooming, in both outfits.
        import KasperLip
        head, lid = KasperLip.shade(head), KasperLip.shade(lid)
    parts = [clothed, head, fringe, eyes, hair, details, specs]
    endpoints = {'Face': lid, 'Lashes': blink}
    raw = bytearray(struct.pack('<4sII', b'P35H', 2, len(parts)))
    raw.extend(head['eyes']['centers'].astype('<f4').tobytes())
    report = {}
    for name, part in zip(SECTIONS, parts, strict=True):
        data, report[name] = pack(name, part, endpoints.get(name),
                                  fit_lids=name == 'Face' and not reference)
        raw.extend(data)
    if len(raw) > 32*1024*1024:
        raise ValueError('P35H too large')
    return raw, report, head, body


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def _write(src, root, reference, melange, *, ramen=False):
    variant = 'ramen' if ramen else 'melange' if melange else ''
    name = 'kasper_'+variant if variant else 'kasper'
    options = dict(melange=melange)
    if ramen:
        options['ramen'] = True
    raw, report, head, garment = assemble(src, reference, **options)
    print(report, flush=True)
    maps = root/'kasper'/variant
    textures(src, maps, head, reference, garment, **options)
    rig = root/'runtime'/(name+'.rig')
    rig.write_bytes(raw)
    files = [rig, *maps.glob('*.png')]
    if variant:
        files.extend((root/'kasper').glob('face*.png'))
    info = dict(sections=report, inputs={p.name: digest(p) for p in sorted(src.glob('kasper*')) if p.is_file()},
                outputs={p.relative_to(root).as_posix(): digest(p) for p in sorted(files)})
    (root/(name+'.json')).write_text(json.dumps(info, indent=2)+'\n')
    return garment


def bake(src, dest, reference=False, *, melange=False, seated=False, ramen=False, carry=False):
    # Keep an installed outfit in sync with the base face maps. A clean
    # destination still receives only the red outfit unless requested.
    carry = carry or (dest/'runtime/kasper_carry.pose').is_file()
    seated = seated or carry or (dest/'runtime/kasper_seated.pose').is_file()
    melange = (melange or seated or (dest/'kasper_melange.json').is_file()
               or (dest/'runtime/kasper_melange.rig').is_file())
    ramen = (ramen or (dest/'kasper_ramen.json').is_file()
             or (dest/'runtime/kasper_ramen.rig').is_file())
    if reference and (melange or ramen):
        raise ValueError('An outfit requires a fitted base model')
    dest.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest) as tmp:
        root = Path(tmp)
        (root/'runtime').mkdir()
        _write(src, root, reference, False)
        if melange:
            garment = _write(src, root, False, True)
            if seated:
                import KasperSeat
                rest = KasperSeat.fit(garment)
                pose = KasperSeat.encode(garment, rest, pack, standing=True)
                (root/'runtime/kasper_seated.pose').write_bytes(pose)
                print('Kasper seated pose', len(pose), 'bytes', flush=True)
                if carry:
                    import KasperCarry
                    import KasperHang
                    held = KasperCarry.fit(KasperHang.fit(garment), rest)
                    # Same geometry checksums as P35S, distinct role on disk.
                    key = KasperSeat.encode(garment, held, pack, standing=True)
                    (root/'runtime/kasper_carry.pose').write_bytes(b'P35C'+key[4:])
        if ramen:
            _write(src, root, False, False, ramen=True)
        # Publish only after building every requested outfit successfully.
        files = sorted(p for p in root.rglob('*') if p.is_file() and p.parent != root)
        for file in files + sorted(root.glob('*.json')):
            target = dest/file.relative_to(root)
            target.parent.mkdir(parents=True, exist_ok=True)
            file.replace(target)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--src', type=Path, default=Path('../ppl'))
    parser.add_argument('--out', type=Path, default=Path('Content/PosadkaData'))
    look = parser.add_mutually_exclusive_group()
    look.add_argument('--melange', action='store_true', help='Also build the grey jersey and short stubble')
    look.add_argument('--carry', action='store_true', help='Also build seated and kros poses')
    look.add_argument('--seated', action='store_true', help='Build both outfits and the seated grey pose')
    look.add_argument('--reference', action='store_true', help='Unfitted project source for comparison')
    parser.add_argument('--ramen', action='store_true', help='Also build the standing yellow outfit')
    opt = parser.parse_args()
    if opt.reference and opt.ramen:
        parser.error('Ramen requires a fitted base model')
    if opt.out.resolve() == Path('Content/PosadkaData').resolve():
        if opt.reference:
            parser.error('Use an isolated --out for the unfitted source')
        if not (opt.out/'materials.json').is_file():
            parser.error('Run RestoreData.ps1 first or choose an isolated --out')
    if opt.out.resolve() == opt.src.resolve():
        parser.error('Source and output directories must differ')
    bake(opt.src, opt.out, opt.reference, melange=opt.melange, seated=opt.seated, ramen=opt.ramen, carry=opt.carry)
