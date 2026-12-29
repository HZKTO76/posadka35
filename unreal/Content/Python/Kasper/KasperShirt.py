"""Tension and compression of the red jersey in the standing pose, in millimetres."""
import numpy as np

from KasperCloth import chart_positions, _shirt, _smooth as ease
from KasperStance import _normals


def _crease(d, width):
    # A narrow recess with a broader ridge below it.
    return .67*np.exp(-((d+width*1.47)/(1.42*width))**2)-np.exp(-(d/width)**2)


def fit(body):
    p = body['positions']
    active = _shirt(body)
    x, y, z = p[active].astype('f8').T*1000.
    side = abs(x)
    front = ease(85, 205, z)*ease(1410, 1347, y)
    # Let the lower hem span the waist instead of pulling the corners
    # back under the abdomen. Carry some of that fullness into the chest.
    waist = ease(1042, 913, y)
    panel = ease(319, 250, side)
    stretch = 8.*waist + 26.*np.exp(-((y-959.)/104.)**2)
    stretch += 34.*np.exp(-((y-1242.)/143.)**2)
    chest = np.exp(-((side-126.)/96.)**2)
    stretch += chest*(16.*np.exp(-((y-1308.)/69.)**2)+6.*waist)
    fall = 19.*ease(128, 2, side)*ease(968, 889, y)
    spread = (16.*waist + 9.*np.exp(-((y-1210.)/126.)**2))*ease(14, 200, side)

    # The sleeve draws material into short converging folds in the axilla.
    # The long diagonal creases run out under the breast rather than meeting
    # in a symmetric V. Offsets are independent on either side.
    drag = np.zeros_like(x)
    for sign, paths in (
            (1, ((1281, .49, 8., 10.), (1309, .21, 5., 11.), (1255, .72, 6., 12.))),
            (-1, ((1278, .32, 9., 12.), (1261, .62, 7., 11.), (1320, .16, 5., 9.)))):
        u = sign*x
        t = 242.-u
        for origin, slope, amplitude, width in paths:
            run = y-origin+slope*t-.00095*t*t
            drag += amplitude*_crease(run, width)*ease(12, 147, u)*ease(281, 222, u)
    # A long compression fold, a broken secondary fold and two shorter
    # creases where the jersey catches at the trouser waistband.
    under = y-1191.-.00091*x*x-6.*np.sin(.018*x+.7)
    drag += (7.2*_crease(under, 11.)+4.4*_crease(under-37.+.07*x, 9.)*ease(158, -85, x))
    low = y-945.-.0013*x*x-.050*x
    drag += ease(918, 950, y)*(7.*_crease(low, 12.)+4.2*_crease(low-34.+.12*x, 8.)*ease(-76, 83, x))

    scale = front*panel
    shift = np.column_stack((np.sign(x)*spread, fall, stretch+drag))*scale[:, None]
    # Round the sloping shoulder cap and set a shallow fold at the armhole.
    cap = ease(148, 280, side)*ease(386, 282, side)*ease(1278, 1430, y)
    shift[:, 1] += cap*(31.+2.*np.sign(x))
    shift[:, 2] += cap*ease(20, 103, z)*13.
    sleeve = ease(239, 282, side)*ease(16, 88, z)*ease(1213, 1260, y)*ease(1431, 1365, y)
    pull = side-269.-.41*(y-1270.)+.019*x
    shift[:, 2] += sleeve*(4.*_crease(pull, 8.)+2.5*_crease(pull-32., 7.))
    q = p.copy()
    q[active] = p[active]+.001*shift
    return dict(body, positions=q, normals=_normals(body, q))


def finish(body, color, normal, *, fitted_binding=False):
    """Press sleeve seams and short tension lines into the existing cotton maps."""
    from PIL import Image
    if color.size != (2240, 1136) or normal.size != color.size:
        raise ValueError('Unexpected jersey atlas size')
    # The source T-shirt is subdivided twice. Bindings appended afterwards
    # reuse small parts of the same chart and must not overwrite the panel.
    tri = body['triangles']
    panels = tri[_shirt(body)[tri[:, 0]]][:85616]
    box = (418, 0, 1767, 583)
    xyz = chart_positions(body, panels, box)
    x, y, z = np.moveaxis(xyz*1000., -1, 0)
    inside = y > 0
    if not 447000 < inside.sum() < 447300:
        raise ValueError('Unexpected cotton chart')
    side = abs(x)
    # Follow the armhole over the shoulder and down into the axilla.
    seam = side-249.-.10*(y-1390.)+.00054*(y-1390.)**2
    cap = ease(1265, 1307, y)
    thread = np.exp(-((abs(seam)-4.3)/1.9)**2)*cap
    thread *= .73+.27*np.cos(.89*(y-.6*z))
    welt = _crease(seam, 4.)*cap
    # The front neckband compresses the jersey. Let the small wrinkles
    # fan away from the seam and die out before reaching the waist.
    phase = x*(1.+.0019*(y-1488.))+.17*(y-1474.)+.006*z
    gather = ease(85, 162, z)*ease(1317, 1459, y)*ease(1519, 1486, y)
    waves = (.68*np.sin(.22*phase+.39*np.sin(.059*x))+.33*np.sin(.37*phase+.6))
    neck = y-1491.-.0017*x*x+.028*x
    binding = ease(90, 142, z)*ease(145, 92, side)
    if fitted_binding:
        # The red tee gets a metric double row from its actual sewn edge.
        binding = 0.
    bead = np.exp(-((abs(neck)-3.4)/1.68)**2)*binding
    # Directional puckering beneath sleeve and across the midriff.
    pull = y-1252.+.43*(251.-side)-.0011*(251.-side)**2+.041*x
    axilla = ease(33, 146, z)*ease(27, 193, side)*ease(315, 261, side)
    drag = axilla*(.82*_crease(pull, 5.)+.54*_crease(pull-21., 4.))
    bunch = y-977.-.00087*x*x-.038*x
    drag += ease(109, 223, z)*ease(76, 246, side)*(_crease(bunch, 5.)+.58*_crease(bunch-36., 8.))
    height = .38*welt+.22*thread+.24*bead+.27*gather*waves+.44*drag
    height += .36*binding*_crease(neck, 3.7)
    tint = 1.+.075*welt+.18*thread+.12*bead+.022*gather*waves+.039*drag
    rgb, normals = np.array(color), np.array(normal)
    x0, y0, x1, y1 = box
    patch = rgb[y0:y1, x0:x1]
    patch[inside] = np.clip(np.rint(patch[inside]*tint[inside, None]), 0, 255)
    # Do not differentiate across UV islands. Match the source convention
    # before UE flips green on import. Texel pitch is about 1.72 mm.
    inner = inside.copy()
    for axis in (0, 1):
        inner &= np.roll(inside, 1, axis) & np.roll(inside, -1, axis)
    dy, dx = np.gradient(height)
    patch = normals[y0:y1, x0:x1]
    field = patch[inner]/127.5-1.
    field[:, 0] -= dx[inner]
    field[:, 1] += dy[inner]
    field /= np.linalg.norm(field, axis=1, keepdims=True)
    patch[inner] = np.rint(127.5*(field+1.))
    return Image.fromarray(rgb), Image.fromarray(normals)
