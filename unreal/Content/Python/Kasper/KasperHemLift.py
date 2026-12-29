"""Standing Ramen. Draw the jersey up over the abdomen. P35H bind space, mm."""
import numpy as np

from KasperCloth import _shirt
from KasperStance import _smooth
import KasperWaistband


def _radius(t, y):
    # Broad lower abdomen, narrower towards the spine. A small asymmetric
    # shift of the centre follows the uneven pull on the two side seams.
    c = np.cos(t)
    r = 275.8+69.2*c-2.6*np.cos(2*t)+.67*np.cos(3*t)-4.92*np.cos(4*t)-1.84*np.cos(5*t)
    r += 2.1*np.sin(t)-1.7*np.sin(3*t+.1)
    r = r - .00137*np.maximum(0., y-1013.)**2*_smooth(-.3, .95, c)
    r -= 1.7*np.exp(-((y-974.-28.*np.sin(t)**2)/7.)**2)*np.sin(t)**4
    r -= (8.+5.*np.sin(t))*np.sin(t)**2*_smooth(1044., 940., y)
    r -= 16.*_smooth(1030., 1130., y) * _smooth(.42, -.4, c)
    r -= 12.*_smooth(985., 1080., y)*np.sin(t)**4
    return r


def _gather(t, y):
    # How far the lower binding has ridden up, fading out before the
    # sleeves and upper chest. Preserve monotonicity up each meridian.
    c = np.cos(t)
    front = _smooth(-.37, .96, c)
    rise = 66.+98.*front+6.*np.sin(t)+3.*np.sin(5.*t+.3)+40.*np.maximum(c, 0.)**4
    high = 1139.+181.*front
    return rise*(np.maximum(0., (high-y)/(high-900.))**1.3)


def _drape(body):
    # The original tee curls under the stomach. Unroll the lower part,
    # retaining small folds relative to its old radius at each height.
    p = body['positions'].copy()
    ids = np.flatnonzero(_shirt(body) & (p[:, 1] < 1.321))
    x, y, z = p[ids].astype(float).T*1000.
    t = np.arctan2(x, z-42.)
    r = np.hypot(x, z-42.)
    front = _smooth(-.37, .96, np.cos(t))
    h = y+_gather(t, y)
    fold = h-900.-_gather(t, 900.)
    # Source meridians at 30 degree intervals, from the lower edge up.
    guide = np.array([[225, 218, 213, 213, 214, 195, 192],
                      [266, 266, 249, 232, 239, 219, 209],
                      [305, 302, 260, 238, 243, 225, 211],
                      [331, 331, 285, 252, 254, 228, 211],
                      [339, 340, 312, 272, 265, 229, 211],
                      [328, 343, 329, 293, 285, 237, 222],
                      [322, 332, 315, 282, 280, 225, 210]])
    vertical = np.array([900., 920., 940., 970., 1000., 1060., 1120.])
    i = np.clip(np.searchsorted(vertical, y)-1, 0, len(guide)-2)
    u = abs(t)*(6./np.pi)
    j = np.minimum(u.astype(int), 5)
    def section(k):
        return guide[k, j]+(u-j)*(guide[k, j+1]-guide[k, j])
    old = section(i)+(section(i+1)-section(i))*(y-vertical[i])/(vertical[i+1]-vertical[i])
    target = _radius(t, h)+8.5+.22*(r-old)
    # A shallow tension roll runs above the hem, breaking into diagonal
    # creases where the print is drawn up towards the sleeve.
    a = fold+3.*np.sin(6.*t)+1.3*np.sin(11.*t-.8)
    target += 2.6*np.exp(-((a-11.)/6.)**2)-1.7*np.exp(-((a-19.)/4.)**2)
    target += 2.0*np.sin(.21*fold+6.*t)*np.sin(t)**2*_smooth(80., 21., fold)
    blend = _smooth(1100.+36.*front, 974.+29.*front, y)
    new = r+blend*(target-r)
    new += 5.*np.exp(-((h-1066.)/29.)**2)*np.sin(t)**4*_smooth(1139., 1100., y)
    moved = h != y
    p[ids[moved]] = np.stack((new*np.sin(t), h, 42.+new*np.cos(t)), axis=1)[moved]*.001
    # The very narrow welt would be flattened by area weighting next to
    # the longer triangles of the print. Refit only the affected patch.
    tri = body['triangles']
    active = tri[_shirt(body)[tri[:, 0]]]
    local, inverse = np.unique(active, return_inverse=True)
    n = KasperWaistband._normals(p[local].astype(float)*1000., inverse.reshape(-1, 3), 0)
    dirty = np.isin(local, active[(p[active] != body['positions'][active]).any((1, 2))])
    normals = body['normals'].copy()
    normals[local[dirty]] = n[dirty]
    return dict(body, positions=p, normals=normals)


def _navel(t, y):
    x = (t+.0127)*315.
    v = y-1004.5
    line = v+.00094*x*x-.039*x+.64*np.sin(.063*x)
    lip = 2.4*np.exp(-((line+6.3)/5.6)**2)-2.8*np.exp(-(line/3.7)**2)
    rim = lip*np.exp(-(x/46.)**2)
    d = (x/13.5)**2+((v+.07*x)/8.5)**2
    rim -= 2.1*np.exp(-(x/8.)**2-((v-9.)/12.)**2)
    return rim-16.7*np.exp(-d)-8.2*np.exp(-.094*d)


def _strip(bottom, top):
    # Zipper two loops with unequal sampling. Both include their UV
    # duplicate at the rear, and share a cut with the next row.
    a, b = np.diff(bottom), np.diff(top)
    advance = np.argsort(np.r_[bottom[:-1]+.5*a, top[:-1]+.5*b]) < len(a)
    i = np.r_[0, np.cumsum(advance)]
    j = np.r_[0, np.cumsum(~advance)]+len(bottom)
    return np.stack((i[:-1], np.where(advance, i[1:], j[1:]), j[:-1]), axis=1)


def _abdomen(body, ring):
    # Seat the skin on the last turned edge. Duplicate only UVs/normals
    # here. Both sides keep the same quantised joint influences.
    edge = body['positions'][ring].astype(float)*1000.
    angle = np.arctan2(edge[:, 0], edge[:, 2]-42.)
    angle = np.r_[angle, angle[0]+2.*np.pi]
    base = np.hypot(edge[:, 0], edge[:, 2]-42.)
    # Spend resolution on the folds around the navel, not the hidden back.
    t = np.r_[np.linspace(angle[0], -.18, 76, endpoint=False),
              np.linspace(-.18, .18, 60, endpoint=False),
              np.linspace(.18, angle[-1], 77)]
    co = np.cos(t)
    r0 = np.interp(t, angle, np.r_[base, base[0]])
    bottom = 915.6-.111*r0*co
    a = np.linspace(.0, np.pi*.5, 17)[1:, None]
    # Overhang the tilted waistband. Parameterising the underside by
    # distance along the curve avoids texture foldover where Y recedes.
    dr = _radius(t, 975.)-r0
    r = r0+dr*(np.sin(a)**1.42)
    h = bottom+(975.-bottom)*(1.-np.cos(a))
    y = h-.111*co*(r-r0)*np.cos(a)
    rows = np.r_[np.arange(980., 994., 5.), np.arange(994., 1016., 1.5),
                 np.arange(1020., 1141., 6.)][:, None]
    upper = _radius(t, rows)+_navel(t, rows)
    r = np.vstack((r, upper))
    y = np.vstack((y, np.broadcast_to(rows, upper.shape)))
    field = np.stack((r*np.sin(t), y, 42.+r*co), axis=-1)
    field[:, -1] = field[:, 0]
    ids = np.r_[ring, ring[0]]
    lip = body['positions'][ids]
    points = np.vstack((lip, lip+[0., .004, 0.], field.reshape(-1, 3)*.001)).astype('f4')
    # At the back, ease the small offset of the real cut from pi to
    # zero well before the front of the chart.
    def u(theta):
        return 1120.+1104./np.pi*(theta-(angle[0]+np.pi)*_smooth(-.5, -.9, np.cos(theta)))
    def chart(theta, height):
        x, v = np.broadcast_arrays(u(theta), 1152.+(1190.-height)*480./375.)
        return np.stack((x, v), axis=-1).reshape(-1, 2)/[2240., 1648.]
    first = chart(angle, points[:len(ids), 1].astype(float)*1000.)
    uv = np.vstack((first, first-[0., 4.*480./375./1648.], chart(t, np.vstack((h, y[len(h):])))))
    faces = np.vstack((_strip(angle, angle), _strip(angle, t)+len(ids)))
    a = np.arange(len(field)*len(t)).reshape(field.shape[:2])+2*len(ids)
    i, j = a[:-1, :-1], a[1:, :-1]
    strip = np.stack((i, i+1, j, j, i+1, j+1), axis=-1).reshape(-1, 3)
    faces = np.vstack((faces, strip))
    normals = KasperWaistband._normals(points.astype(float)*1000., faces, 0)
    joints, weights = _bind(body, ids, angle, t, field)
    rgba = np.zeros((len(points), 4), dtype='u1')
    rgba[:, 0] = np.rint(132.+2.*np.sin(.04*points[:, 0]*1000.))
    rgba[:, 3] = 255
    return dict(positions=points, normals=normals.astype('f4'), triangles=faces,
                uv=uv.astype('f4'), joints=joints, weights=weights, colors=rgba)


def _bind(body, ids, angle, t, field):
    # Fade from actual hip weights to the lumbar chain over the lower
    # abdomen. No new joints or changes to the sitting character.
    count = len(ids)
    base = np.zeros((count, 25))
    np.add.at(base, (np.arange(count)[:, None], body['joints'][ids]), body['weights'][ids])
    initial = np.stack([np.interp(t, angle, col) for col in base.T], axis=-1)
    y = field[:, :, 1]
    influence = _smooth(915., 1030., y)
    w = (1.-influence[:, :, None])*initial
    w[:, :, 0] += influence*np.interp(y, [920., 1010., 1135.], [162., 56., 11.])
    w[:, :, 2] += influence*np.interp(y, [920., 1010., 1135.], [2., 13., 42.])
    w[:, :, 1] += 255.-w.sum(axis=2)
    w = w.reshape(-1, 25)
    joints = np.argsort(-w, axis=1, kind='stable')[:, :4]
    weights = np.take_along_axis(w, joints, axis=1)
    weights = np.rint(255.*weights/weights.sum(1, keepdims=True))
    weights[:, 0] += 255.-weights.sum(1)
    return (np.vstack((body['joints'][np.tile(ids, 2)], joints)).astype('u1'),
            np.vstack((body['weights'][np.tile(ids, 2)], weights)).astype('u1'))


def fit(body):
    from KasperBake import merge
    body, ring = KasperWaistband.trim(_drape(body))
    body['uv'][:, 1] *= 1136./1648.
    return merge([body, _abdomen(body, ring)])
