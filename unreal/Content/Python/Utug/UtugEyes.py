"""Utug's slate irises on the measured P35H globes. Linear RGB, A = roughness."""
import numpy as np

import KasperEyes
from KasperEyes import _smooth as ease


def build(eyes):
    layer = KasperEyes.build(eyes)
    # Retain both original visual axes, wet corneal domes, UVs and gaze weights.
    # Distances are measured perpendicular to each converged axis in millimetres.
    for side, centre in enumerate(eyes['centers']):
        ids = np.flatnonzero(layer['joints'][:, 0] == 25+side)
        axis = layer['normals'][ids[0]].astype(float)
        points = (layer['positions'][ids].astype(float)-centre)*1000.
        r = np.linalg.norm(np.cross(points, axis), axis=1)
        u, v = layer['uv'][ids].astype(float).T-.5
        phi = np.arctan2(-v, u)+side*1.73

        # Break up the collarette and the radial bundles separately on either
        # side. Keep the angular frequencies resolvable with 72 samples per ring.
        arc = 2.92+.14*np.cos(5.*phi)+.08*np.sin(11.*phi)
        collar = np.exp(-((r-arc)/.30)**2)
        bundles = (.22*np.sin(23.*phi+.49*r)+.13*np.cos(14.*phi-.76*r)
                   + .09*np.sin(8.*phi+.68*r))
        crypts = ease(.4, 1., np.cos(9.*phi-.62*r))*np.exp(-((r-arc-.36)/.42)**2)
        light = (1.+bundles-.38*crypts)*(1.-.78*ease(4.54, 5.77, r))
        stroma = light[:, None]*[12., 17., 21.]+collar[:, None]*[5., 4., 1.]
        # A 4.2 mm pupil under room lighting. The gentle limbal falloff
        # blends into the existing nasal warmth and the sclera at the poles.
        iris = 1.+(stroma-1.)*ease(1.94, 2.26, r)[:, None]
        rgba = layer['colors'][ids].astype(float)
        white = rgba[:, :3]*[.78, .84, .88]
        edge = ease(5.68, 6.49, r)
        rgb = iris+(white-iris)*edge[:, None]
        amount = ease(13., 9., r)[:, None]
        rgba[:, :3] += amount*(rgb-rgba[:, :3])
        # Continuous film across pupil and iris. Catchlights come from the
        # scene lights, so the response stays consistent through eye motion.
        rgba[:, 3] = 35.+21.*ease(6.1, 8.3, r)
        layer['colors'][ids] = np.rint(np.clip(rgba, 0., 255.)).astype('u1')
    return layer
