"""Witness-only skin finish. Apply once after the original kros atlases are unpacked."""
import numpy as np
from PIL import Image

from KasperCloth import chart_positions
from UtugPortrait import bell, ramp

SIZE = (2048, 4096)


def _chart(head):
    """Restrict the raster to the front of the face, excluding the lower neck strip."""
    x, y, z = head['positions'].T*1000.
    mask = (z > 92.) & (y > 1535.) & (y < 1714.) & (head['uv'][:, 1] < .8)
    tri = head['triangles']
    faces = tri[mask[tri].any(axis=1)]
    corners = head['uv'][faces]*SIZE
    lo = 2*np.floor(corners.min((0, 1))*.5).astype(int)-4
    hi = 2*np.ceil(corners.max((0, 1))*.5).astype(int)+4
    if (lo < 0).any() or hi[0] > SIZE[0] or hi[1] > 13*SIZE[1]//16:
        raise ValueError('Unexpected witness head UV layout')
    box = tuple(np.r_[lo, hi])
    return box, chart_positions(head, faces, box, SIZE)*1000.


def _details(xyz, eyes):
    x, y, z = np.moveaxis(xyz, -1, 0)
    centre = eyes[:, 0].mean()
    side = abs(x-centre)
    front = ramp(98., 132., z)*ramp(1540., 1554., y)*ramp(1710., 1691., y)
    # Compute local texel spacing in mm. A jump across a UV island must never
    # produce a deep groove, nor should either side of the lip opening.
    dv, du = (np.linalg.norm(v, axis=2) for v in np.gradient(xyz, axis=(0, 1)))
    front *= ramp(.6, .36, np.maximum(du, dv))*ramp(.025, .075, np.minimum(du, dv))

    # The eye rims move during a blink. Start the creases just outside them,
    # centred independently on the left and right outer canthi.
    lateral = np.where(x > centre, x-eyes[0, 0], eyes[1, 0]-x)
    level = y-np.where(x > centre, eyes[0, 1], eyes[1, 1])
    lid = ramp(20., 15., lateral)*ramp(11., 6., abs(level))*ramp(9., 15., side)
    front *= 1.-lid
    d = lateral-16.
    end = np.where(x > centre, 15.5, 17.)
    taper = ramp(1., 4., d)*ramp(end, 7., d)
    furrow = taper*(bell((level+1.7+.008*d*d)/.40)
                     +.73*bell((level+2.8+.48*d)/.54))

    # Keep the original wet lip colour. Feather the stubble before the vermilion.
    mouth = y-1599.-.005*side**2
    lip = ramp(30., 16., side)*bell(mouth/5.4)*ramp(150., 161., z)
    chin = bell(side/22.)*bell((y-1568.)/15.)*ramp(1588., 1581., y)
    upper = bell((side-10.)/12.)*bell((mouth-12.)/4.)*ramp(5., 9., mouth)
    beard = (.86*chin+.57*upper)*(1.-lip)
    oily = (bell(side/13.)*bell((y-1645.)/26.)*ramp(150., 166., z)
            +.75*bell(side/34.)*bell((y-1686.)/13.))

    # Pin detail to the bind atlas. Scale the follicle counts by the area
    # represented by each texel, keeping the mouth and nose from oversampling.
    rng = np.random.default_rng(351414)
    area = np.minimum(.085, du*dv)
    density = rng.random(y.shape, dtype='f4')
    follicles = (density < .56*beard*area).astype('f4')
    follicles *= .52+.48*rng.random(y.shape, dtype='f4')
    # On this chart +U is down the face, with a slight outward tilt at the chin.
    stroke = np.roll(follicles, 1, axis=1)
    stroke = np.where(x > centre, np.roll(stroke, -1, axis=0), np.roll(stroke, 1, axis=0))
    roots = np.maximum(follicles, .40*stroke)
    pores = (rng.random(y.shape, dtype='f4') < area*(1.45+.9*oily)).astype('f4')
    pores *= (1.-lip)*(.45+.55*rng.random(y.shape, dtype='f4'))
    grain = rng.standard_normal(y.shape, dtype='f4')
    # Height in mm. The normal map uses +V up, whereas atlas rows increase down.
    height = front*(.005*grain-.020*pores-.031*roots-.046*furrow)
    dy, dx = np.gradient(height)
    tone = front*(.78*grain-4.3*pores-33.*roots-1.8*beard-4.7*furrow)
    # Red is perceptual roughness. The game adds 0.07 in the face material.
    roughness = front*(3.3*grain+6.*pores+8.*roots+3.*beard-13.*oily-10.*lip)
    return tone, -front*dx/np.maximum(.09, du), front*dy/np.maximum(.09, dv), roughness


def finish(head, folder):
    """Update the three staged maps without changing the suit or shared materials."""
    box, xyz = _chart(head)
    tone, nx, ny, rough = _details(xyz, head['eyes']['centers']*1000.)
    for name in ('face', 'face_n', 'face_r'):
        path = folder/(name+'.png')
        with Image.open(path) as source:
            atlas = source.convert('RGB')
        response = name == 'face_r'
        region = tuple(v//2 for v in box) if response else box
        if atlas.size != ((1024, 2048) if response else SIZE):
            raise ValueError('Unexpected Utug texture dimensions')
        patch = np.array(atlas.crop(region), dtype='f4')
        if name == 'face':
            patch += tone[:, :, None]
        elif response:
            h, w = patch.shape[:2]
            patch[:, :, 0] += rough.reshape(h, 2, w, 2).mean(axis=(1, 3))
        else:
            active = (nx != 0.) | (ny != 0.)
            n = patch[active]/127.5-1.
            n[:, 0] += nx[active]
            n[:, 1] += ny[active]
            n /= np.maximum(.01, np.linalg.norm(n, axis=1, keepdims=True))
            patch[active] = 127.5*(1.+n)
        atlas.paste(Image.fromarray(np.clip(np.rint(patch), 0, 255).astype('u1')), region)
        atlas.save(path)
