"""Kasper's dark brown eyes. Linear P35H colour and roughness in byte units."""
import numpy as np

from KasperCloth import _smooth as ease


def fit(layer, eyes):
    """Refine the tinted Eye layer in bind space, before either globe rotates."""
    rgba = layer['colors'].astype(float)
    for i, centre in enumerate(eyes['centers']):
        mask = layer['joints'][:, 0] == 25+i
        # KasperEyes starts each corneal cap at the pole. Measure millimetres
        # perpendicular to its gaze axis, including the slight convergence.
        axis = layer['normals'][mask][0].astype(float)
        offset = (layer['positions'][mask].astype(float)-centre)*1000.
        r = np.linalg.norm(np.cross(offset, axis), axis=1)
        u, v = layer['uv'][mask].T.astype(float)-.5
        phi = np.arctan2(-v, u)
        nasal = -np.sign(centre[0])*r*np.cos(phi)
        rgb = rgba[mask, :3]

        # Lift the stroma between the pupil and limbus. Keep the source
        # fibres, breaking the collarette into uneven arcs around crypts.
        p = phi + .57*i
        arc = 3.16 + .19*np.sin(5.*p) + .11*np.cos(11.*p+.6*i)
        bundles = np.sin(13.*p+.37*r) + .56*np.cos(21.*p-.47*r)
        crypts = ease(.35, 1.4, bundles)*np.exp(-((r-arc-.27)/.45)**2)
        stroma = ease(2.17, 2.72, r)*ease(5.77, 4.48, r)
        pigment = stroma*(1. + .27*bundles - .76*crypts)
        collar = np.exp(-((r-arc)/.31)**2)*stroma
        rgb += pigment[:, None]*[7.8, 4.5, 2.1] + collar[:, None]*[4.2, 2.2, .6]

        # A narrow, less saturated transitional band over the dark rim.
        # Soften the abrupt white edge without a second dark ring.
        rim = np.exp(-((r-5.89)/.23)**2)
        rgb += rim[:, None]*[3., 4.4, 5.]
        # Subtle conjunctival flush, strongest nasally, tapering to zero
        # before the limbus. Keep the original falloff under the lids.
        vessels = ease(.76, 1., np.sin(14.*p+.6*np.sin(1.15*r+4.*p)))
        flush = (.32 + .48*ease(6.6, 11., nasal) + .2*vessels)*ease(6., 9.1, r)
        rgb *= 1. - flush[:, None]*[.025, .14, .12]
        rgba[mask, :3] = rgb
        # One continuous wet film over pupil and iris. No light direction
        # or catchlight encoded in either channel.
        film = ease(6.2, 8.15, r)
        rgba[mask, 3] = 36. + film*np.maximum(0., rgba[mask, 3]-36.)

    return dict(layer, colors=np.rint(np.clip(rgba, 0., 255.)).astype('u1'))
