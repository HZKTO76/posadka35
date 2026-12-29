"""Linear RGB and wet-film roughness on Kasper's P35H sclera, after KasperIris."""
import numpy as np

from KasperEyes import _smooth as ease


def _conjunctiva(x, y, side):
    # At ~1 mm between rings, individual thin vessels would alias. Model
    # their diffuse tint where several branch through the conjunctiva.
    reach = abs(x)
    phase = 1.76*side + 2.41*(x < 0.)
    bend = .49*np.sin(.87*reach+phase) + .23*np.cos(1.62*reach-.71*phase)
    bundle = np.exp(-((y+1.80-bend)/.78)**2)
    branch = np.exp(-((y+.48+.64*bend)/.64)**2)
    return (bundle+.6*branch*ease(11.7, 9., reach))*ease(7.15, 9.4, reach)*ease(13., 11., reach)


def fit(layer, eyes):
    """Soften the limbal transition and retain light in the canthi."""
    colors = layer['colors'].copy()
    for side, centre in enumerate(eyes['centers']):
        ids = np.flatnonzero(layer['joints'][:, 0] == 25+side)
        # Use distance to the converged visual axis in mm. The globe centre
        # and the corneal pole are offset in the bind-space projection.
        axis = layer['normals'][ids[0]].astype(float)
        points = (layer['positions'][ids].astype(float)-centre)*1000.
        radius = np.linalg.norm(np.cross(points, axis), axis=1)
        white = radius >= 6.23-1.e-4
        r, ids = radius[white], ids[white]
        x, y = points[white, :2].T
        x = -np.sign(centre[0])*x

        # Cool translucent edge outside the iris. Previous layers applied
        # peripheral attenuation repeatedly. Preserve some of their variation
        # while lifting the very dark corners before scene shadowing.
        limbus = np.exp(-((r-6.13)/.55)**2)
        outer = ease(7.4, 13.7, r)
        rgb = ([80., 74., 70.] - limbus[:, None]*[20., 19., 16.]
               - outer[:, None]*[26., 28., 28.])
        # Broad colour falloff under the upper and lower lids. These vertices
        # move with gaze, so avoid baking a fixed lid edge or catchlight.
        arch = .65*ease(-4., -11., x) + .60*ease(7.8, 11.7, x)
        upper = ease(0., 3.6, y+arch)
        lower = ease(-1.45, -4., y)
        rgb *= (1.-.32*upper-.14*lower)[:, None]
        medial = ease(6.9, 11.6, x)
        blush = .38*ease(7.4, 12., abs(x)) + .62*medial
        rgb += blush[:, None]*[2., -8., -6.]
        rgb += _conjunctiva(x, y, side)[:, None]*[1., -6., -4.]

        # Carry the corneal film onto the bulbar conjunctiva. Blend back to
        # the original finish beyond the exposed portion of either globe.
        film = 36. + 23.*ease(6., 9.2, r) + 5.*outer
        amount = .84*ease(14., 11.8, r)
        old = colors[ids].astype(float)
        painted = old + amount[:, None]*(np.column_stack((rgb, film))-old)
        colors[ids] = np.rint(np.clip(painted, 0., 255.)).astype('u1')
    return dict(layer, colors=colors)
