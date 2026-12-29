"""Fit the soft lower face on the common cage, in P35H millimetres."""
import numpy as np

from KasperCloth import _smooth as ease
from KasperHead import _normals


def _shape(points, melange):
    x, y, z = points.T
    width = abs(x)
    result = points.copy()
    if melange:
        # The seated portrait shows the front plane of the far cheek and
        # the side of the near one. Keep the angle of the jaw and leave a
        # diagonal band above the necklace untouched.
        cheek = ease(40., 104., width)*ease(60., 102., z)
        cheek *= ease(1544., 1595., y+.55*(z-100.))*ease(1633., 1603., y)
        result[:, 0] -= 11.8*np.sign(x)*cheek
        result[:, 2] -= 3.*cheek
    else:
        # Round the hollow below the cheekbone in front of the ear.
        # The fuller side is on the viewer's left in the outdoor portrait.
        cheek = ease(54., 91., width)*ease(48., 86., z)
        cheek *= ease(1566., 1629., y)*ease(1654., 1627., y)
        cheek *= 1.-ease(1621., 1638., y)*ease(88., 70., z)
        offset = cheek*np.where(x < 0., 16., 4.)
        result[:, 0] += np.sign(x)*offset
        result[:, 2] += .28*offset
        # Continue the jaw into the lower neck without a second bulge
        # behind the cheek. The chain bears on the surface farther back.
        under = ease(63., 126., width)*ease(26., 73., z)
        under *= ease(1533., 1561., y)*ease(1597., 1567., y)
        result[:, 0] -= np.sign(x)*under*np.where(x < 0., 5.4, 2.6)

        # Lower the crease along an asymmetric arc under the chin. Keep
        # the attachment above the collar and roll the upper bank forward.
        h = y-(1498.-.12*x+.006*x*x)
        pad = ease(-53., -16., x)*ease(62., 25., x)*ease(115., 136., z)
        pad *= ease(-20., 2., h)*ease(1550., 1524., y)
        result[:, 1] -= 6.85*pad*(.83+.17*np.cos(.065*x))*np.exp(-((h-5.)/24.)**2)
        result[:, 2] += 5.4*pad*(.86+.21*np.exp(-((h-16.)/11.)**2))
        # The sides of the crease curve up and back over the shoulders.
        # Flatten the roll into the outer edge where the chain is visible.
        arc = y-(1498.+.00485*x*x+.038*x)
        side = ease(28., 67., width)*ease(120., 98., width)*ease(86., 112., z)
        edge = side*ease(-12., 0., arc)*ease(53., 32., arc)
        result[:, 2] += edge*(4.2*np.exp(-((arc-19.)/16.)**2)-4.*np.exp(-(arc/10.)**2))
    return result


def fit(head, melange=False):
    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    source = head['positions'][first]
    before = source.astype(float)*1000.
    points = _shape(before, melange)
    oral = ids[head['source_uv'][:, 1] > .86]
    points[oral] = before[oral]
    p = (points*.001).astype('f4')
    moved = (source != p).any(1)
    # Recompute the shading frame on the changed quads and their border.
    # Both UV charts share the same cage along the jaw seam.
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    dirty = np.zeros(len(source), bool)
    dirty[q[moved[q].any(1)]] = True
    affected = dirty[ids]
    n = head['normals'].copy()
    n[affected] = _normals(points, q)[ids[affected]]
    ao = head['ao']
    if not melange:
        # Attenuate indirect light where the lower jaw shields the neck.
        x, y, z = before.T
        arc = y-(1498.+.00485*x*x+.038*x)
        band = ease(113., 81., abs(x))*ease(91., 119., z)
        occlusion = band*np.exp(-(arc/8.5)**2)
        ao = np.rint(ao*(1.-.29*occlusion[ids])).astype('u1')
    return dict(head, positions=p[ids], normals=n, ao=ao)
