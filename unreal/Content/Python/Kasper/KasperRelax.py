"""Settle the shoulders and wrists over the fitted P35H garment, in metres."""
import numpy as np
from KasperStance import _normals, _smooth


def fit(body):
    """Apply after KasperCloth.refine so the two sides of each cuff move as one."""
    p = body['positions'].astype('f8')
    posed = p.copy()
    x, y, z = p.T
    k = body['kind']
    sign = np.sign(x)
    lateral = np.abs(x)
    arm = (k == 0) & (y < 1.39)
    shirt = (k == 1) & (body['uv'][:, 1] < .515)
    # The relaxed upper arm adducts with a slight forward roll. A common
    # displacement field across the axilla keeps cloth beside the upper arm.
    # Fade completely before the neck, central chest, abdomen and shirt hem.
    height = _smooth(.970, 1.194, y)*_smooth(1.535, 1.450, y)
    # Leave the front panel of the shirt clear for separate fabric work.
    across = _smooth(.226, .116, z)
    limb = _smooth(.163, .417, lateral)*across
    shoulder = height*limb*(shirt | arm)
    elbow = _smooth(.86, 1.092, y)*_smooth(1.256, 1.105, y)
    hinge = elbow*_smooth(.285, .484, lateral)*across*(shirt | arm)
    posed[:, 0] -= sign*(shoulder*(.045+.003*sign)+hinge*.021)
    posed[:, 1] -= shoulder*(.028-.003*sign)+hinge*.009
    posed[:, 2] += shoulder*(.020+.004*sign)+hinge*.017

    # Rotate each hand about the wrist, preserving finger spacing. Let one
    # hand lie slightly ahead of the other, with no mirrored lock at the hips.
    forearm = arm*_smooth(1.165, .892, y)
    turn = (.318+.035*sign)*_smooth(.992, .834, y)
    dx, dy = lateral-.317, y-.861
    cs, sn = np.cos(turn), np.sin(turn)
    posed[:, 0] += sign*forearm*((cs-1.)*dx-sn*dy-.005)
    posed[:, 1] += forearm*(sn*dx+(cs-1.)*dy-.024+.005*sign)
    posed[:, 2] += forearm*(.018+.019*sign)
    posed = posed.astype(body['positions'].dtype)
    return dict(body, positions=posed, normals=_normals(body, posed))
