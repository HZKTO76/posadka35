"""Alternative tops for the kros witness. Bind coordinates below are millimetres.

Keep the witness's own hands, trousers, socks and shoes, including their weights.
His original jacket has no underlying arms. Sleeves, arms and torso are cut here
on the P35H skeleton. Only the body section and its two atlases are touched.
"""
import numpy as np
from PIL import Image, ImageDraw


# UV rectangles in the old upper-body charts. V runs down the P35H atlas.
CHARTS = {
    'body': (.213, .012, .792, .608), 'sleeve': (.811, .012, .981, .39),
    'rib': (.811, .409, .981, .608), 'shirt': (.474, .69, .616, .979),
    'skin': (.64, .69, .843, .979), 'button': (.866, .69, .981, .81),
    'pearl': (.866, .83, .981, .978),
}
PALETTE = {'teal': (47, 111, 111), 'wine': (117, 35, 57), 'school': (31, 39, 53)}
PI = np.pi


def _ease(a, b, t):
    u = np.clip((t-a)/(b-a), 0, 1)
    return u*u*(3-2*u)


def _unit(v):
    return v/np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1.e-12)


def _profile(y, keys):
    """Cubic Hermite interpolation. Horizontal tangents at each extremum."""
    x, z = np.array(keys, dtype=float).T
    d = np.diff(z)/np.diff(x)
    m = np.r_[d[0], np.where(d[:-1]*d[1:] <= 0, 0., .5*(d[:-1]+d[1:])), d[-1]]
    i = np.clip(np.searchsorted(x, y)-1, 0, len(x)-2)
    span = x[i+1]-x[i]
    f = np.clip((y-x[i])/span, 0, 1)
    return z[i]+(z[i+1]-z[i])*f*f*(3-2*f)+span*f*(1-f)*((1-f)*m[i]-f*m[i+1])


def _weights(v, arm):
    """Blend across the same 1093 mm elbow and 838 mm wrist as hero.gait."""
    x, y = v['p'][:, :2].T*1000
    upper = np.where(x > 0, 5, 9)
    if arm:
        shoulder = _ease(1320, 1500, y)*(.92-.41*_ease(140, 216, np.abs(x)))
        elbow = _ease(1036, 1143, y)
        wrist = _ease(860, 815, y)
        joints = [upper, upper+1, upper+2, np.full_like(upper, 2)]
        weights = [elbow-shoulder, 1-elbow-wrist, wrist, shoulder]
    else:
        spine = _ease(880, 1090, y)
        chest = _ease(1070, 1265, y)
        neck = _ease(1390, 1575, y)*_ease(170, 65, np.abs(x))*.70
        armhole = .49*_ease(108, 211, np.abs(x))*_ease(1250, 1380, y)
        # Pelvis has faded out by 1090 mm, neck starts only at 1390.
        # Reuse that channel so shoulder and neck can pull simultaneously.
        joints = [np.where(y > 1390, 3, 0), np.ones_like(upper), np.full_like(upper, 2), upper]
        weights = [1-spine+neck, spine-chest, chest-neck-armhole, armhole]
    w = np.maximum(np.column_stack(weights), 0.)
    w /= w.sum(axis=1, keepdims=True)
    order = np.argsort(-w, axis=1, kind='stable')
    v['joint'] = np.take_along_axis(np.column_stack(joints), order, axis=1)
    packed = np.rint(255*np.take_along_axis(w, order, axis=1)).astype(int)
    packed[:, 0] += 255-packed.sum(axis=1)
    v['weight'] = packed


class _Cut:
    def __init__(self, vertices, triangles):
        # Validated topology of UtugBake.tuxedo. These are whole connected
        # components, with no shared triangles at the cuffs or waist.
        if len(vertices) != 16782 or triangles.shape != (28813, 3):
            raise ValueError('Expected the kros witness body')
        ids = np.r_[0:3564, 5658:6985, 14946:16782]
        if not np.array_equal(vertices['color'][ids, 0], np.repeat([128, 230, 102], [3564, 1327, 1836])):
            raise ValueError('Unexpected witness garment boundaries')
        remap = np.full(len(vertices), -1, dtype='<i4')
        remap[ids] = np.arange(len(ids))
        tri = remap[triangles]
        if np.any((tri.min(1) < 0) != (tri.max(1) < 0)):
            raise ValueError('Garment shares a triangle with retained body')
        self.vertices = [vertices[ids]]
        self.triangles = [tri[tri[:, 0] >= 0]]
        self.size = len(ids)

    def join_wrist(self, side, columns):
        """Join the open P35H wrist to the first row of a short-sleeved forearm."""
        body, faces = self.vertices[0], self.triangles[0]
        hand = faces[np.all(faces < 3564, axis=1)]
        # Count edges after welding the UV splits. Keep the original weights
        # and normals on both charts, even when the wrist twists.
        _, first, weld = np.unique(body['p'][:3564], axis=0, return_index=True, return_inverse=True)
        hand = first[weld.reshape(-1)[hand]]
        edges = np.vstack((hand[:, [0, 1]], hand[:, [1, 2]], hand[:, [2, 0]]))
        _, start, count = np.unique(np.sort(edges, axis=1), axis=0, return_index=True, return_counts=True)
        boundary = edges[start[count == 1]]
        boundary = boundary[side*body['p'][boundary[:, 0], 0] > 0]
        ids = boundary[:, 0]
        x, y, z = body['p'][ids].T
        if len(ids) != 20 or not np.all((y > .848) & (y < .86)):
            raise ValueError('Unexpected P35H wrist outline')
        angle = np.arctan2(x-x.mean(), z-z.mean())
        order = np.argsort(angle)
        ids = ids[order]
        if set(map(tuple, boundary)) != set(zip(np.roll(ids, -1), ids)):
            raise ValueError('Discontinuous P35H wrist')
        ring = body[np.r_[ids, ids[0]]].copy()
        # Tangent follows increasing U along the new skin chart.
        points = ring['p'][:-1]
        du = np.roll(points, -1, axis=0)-np.roll(points, 1, axis=0)
        n = ring['n'][:-1]
        ring['t'][:-1] = _unit(du-n*np.sum(n*du, axis=1, keepdims=True))
        ring['t'][-1] = ring['t'][0]
        ring['sign'] = -1
        a, _, c, d = CHARTS['skin']
        ring['uv'][:, 0] = np.linspace(a, c, len(ring))
        ring['uv'][:, 1] = d
        upper = self.vertices[-1]
        upper['uv'][:, 1] -= .006*(upper['uv'][:, 1]-CHARTS['skin'][1])/(d-CHARTS['skin'][1])
        offset = self.size-len(upper)
        # Merge the two rings in angular order without T junctions.
        phi = angle[order].astype(float)
        phi = np.r_[phi, phi[0]+2*PI]
        step = 2*PI/(columns-1)
        i = j = 0
        strip = []
        while i+1 < len(ring) or j+1 < columns:
            lo, hi = self.size+i, offset+j
            if j+1 == columns or (i+1 < len(ring) and .5*(phi[i]+phi[i+1]) < -PI+(j+.5)*step):
                strip.append((lo, lo+1, hi))
                i += 1
            else:
                strip.append((lo, hi+1, hi))
                j += 1
        self.vertices.append(ring)
        self.triangles.append(np.asarray(strip, dtype='<i4'))
        self.size += len(ring)

    def panel(self, points, fabric, rough, *, arm=False, closed=True, flip=False):
        rows, cols, _ = points.shape
        v = np.zeros(rows*cols, dtype=self.vertices[0].dtype)
        v['p'] = points.reshape(-1, 3)*.001
        u = np.gradient(points, axis=1)
        if closed:
            u[:, 0] = u[:, -1] = (points[:, 1]-points[:, -2])*.5
        t = _unit(u)
        n = _unit(np.cross(t, np.gradient(points, axis=0)))
        v['t'] = t.reshape(-1, 3)
        v['n'] = n.reshape(-1, 3)*(-1 if flip else 1)
        v['sign'] = 1 if flip else -1
        a, b, c, d = CHARTS[fabric]
        v['uv'][:, 0] = np.tile(np.linspace(a, c, cols), rows)
        v['uv'][:, 1] = np.repeat(np.linspace(d, b, rows), cols)
        v['color'] = (rough, 0, 0, 255)
        _weights(v, arm)
        i = np.arange(rows*cols).reshape(rows, cols)[:-1, :-1].ravel()
        faces = np.vstack((np.column_stack((i, i+1, i+cols)),
                           np.column_stack((i+1, i+1+cols, i+cols))))
        if flip:
            faces = faces[:, ::-1]
        self.vertices.append(v)
        self.triangles.append((faces+self.size).astype('<i4'))
        self.size += len(v)


def _grid(a, b, m, n):
    return np.meshgrid(np.linspace(-PI, PI, n+1), np.linspace(a, b, m))


def _neckline(phi):
    """Fit around the P35H witness neck, including the slope of the traps."""
    f = np.cos(phi)
    # Horizontal radii in mm at the top edge, measured from Z=26.
    r = _profile(np.degrees(np.arccos(f)), [(0, 61), (30, 67), (60, 74),
                 (75, 80), (93, 87), (105, 86), (120, 78), (135, 68),
                 (150, 59), (165, 54), (180, 52)])
    return np.stack((r*np.sin(phi), 1524-57*np.maximum(f, 0.)**2, 26+r*f), axis=-1)


def _torso(phi, h, style, lift=0):
    """Back, shoulder slope, sternum, bunching over the belt and diagonal pulls."""
    f, s = np.cos(phi), np.sin(phi)
    front = np.maximum(0., f)
    width = _profile(h, [(910, 181), (953, 183), (1010, 175), (1120, 167),
                         (1250, 169), (1360, 180), (1442, 205), (1475, 190),
                         (1495, 161), (1508, 119), (1520, 68)])
    back = _profile(h, [(910, -129), (1030, -109), (1150, -94), (1340, -114),
                        (1420, -104), (1470, -79), (1500, -58), (1520, -24)])
    chest = _profile(h, [(910, 169), (1030, 176), (1110, 165), (1230, 151),
                         (1340, 143), (1400, 127), (1470, 117), (1520, 85)])
    loose = {'teal': 0, 'wine': 3, 'school': 5}[style]*(1-_ease(1360, 1470, h))
    waist = 1-_ease(995, 1170, h)
    bias = 9*np.sin(phi*3+.7)+4*np.cos(phi*7-.5)
    fold = (3.1*np.sin(h*.098+2*phi+.043*bias)+1.8*np.sin(h*.19-4*phi))*waist
    fold += 2.6*np.sin(9*phi+.009*h+.55*np.cos(.024*h))*(1-_ease(1320, 1440, h))
    pull = (h-1250+66*np.abs(s)+bias)*.081
    fold += np.sin(pull)*3*np.abs(s)**3*np.exp(-((h-1260)/123)**2)
    radial = fold+loose+lift
    x = s*(width+radial)
    if style == 'school':
        # Shape the side seam under the knitted sleeve, clear of the placket.
        x -= 15*s**5*(1-_ease(1140, 1310, h))
    y = h-65*front**3*_ease(1380, 1520, h)+bias*.44*waist
    z = (back+chest)*.5+f*((chest-back)*.5+radial)
    p = np.stack(np.broadcast_arrays(x, y, z), axis=-1)
    if np.any(h > 1470):
        top = np.stack((68*s, 1520-65*front**3, 30.5+54.5*f), axis=-1)
        p += (_neckline(phi)-top)*_ease(1470, 1520, h)[..., None]
    return p


def _arms(cut, style, side):
    school = style == 'school'
    def tube(phi, h, cloth, rim=0):
        s, f = np.sin(phi), np.cos(phi)
        x = _profile(h, [(818, 183), (910, 189), (1060, 192), (1110, 184),
                         (1310, 189), (1390, 185), (1450, 161), (1475, 146)])
        z = _profile(h, [(818, 15), (880, 5), (1010, 3), (1110, -5), (1290, -11),
                         (1370, -5), (1450, 6), (1475, 10)])
        if cloth:
            rx = _profile(h, [(818, 42), (871, 45), (905, 51), (1065, 54),
                              (1150, 57), (1280, 60), (1360, 62), (1410, 59),
                              (1450, 47), (1475, 24)])
            rz = _profile(h, [(818, 47), (899, 54), (1120, 66), (1340, 77),
                              (1390, 78), (1450, 57), (1475, 30)])
            tension = np.exp(-((h-1095)/78)**2)+.72*np.exp(-((h-894)/55)**2)
            wrinkle = 3.6*tension*np.sin(h*.165+2.8*f+side*s)
            wrinkle += (2.1*np.sin(phi*6+.021*h)+2.2*np.cos(3*phi-.085*h))*(1-_ease(1390, 1475, h))
            rim = rim+wrinkle
            if school:
                # Compress the inside of the sleeve at the crook of the arm.
                inset = 17*_ease(840, 930, h)*(1-_ease(1145, 1300, h))
                x += .5*inset
                rx -= .5*inset
        else:
            rx = _profile(h, [(818, 14), (836, 20.5), (858, 24), (909, 31), (1010, 40),
                              (1060, 41), (1100, 37), (1140, 41), (1230, 47), (1290, 45)])
            rz = _profile(h, [(818, 21), (838, 28), (860, 33), (960, 40), (1045, 50),
                              (1100, 42), (1160, 50), (1235, 52), (1290, 55)])
            rim = rim+1.4*np.sin(phi*3+.012*h)*_ease(822, 870, h)
            rim += 2.1*f*np.exp(-((h-1020)/95)**2)
        y = h+side*s*(1-_ease(1230, 1370, h))*(_ease(1130, 1210, h)*12)
        return np.stack((side*x+s*(rx+rim), y, z+f*(rz+rim)), axis=-1)
    if not school:
        phi, h = _grid(869, 1270, 43, 48)
        cut.panel(tube(phi, h, False), 'skin', 139, arm=True)
        cut.join_wrist(side, phi.shape[1])
    hem = {'teal': 1211, 'wine': 1200, 'school': 830}[style]
    phi, h = _grid(hem, 1475, 71 if school else 37, 56)
    cut.panel(tube(phi, h, True), 'sleeve', 215, arm=True)
    phi, h = _grid(hem-3, hem+(49 if school else 16), 12, 56)
    k = (h-h.min())/np.ptp(h)
    lift = 1.5+1.8*np.sin(k*PI)+.75*np.cos(4*PI*k)
    cut.panel(tube(phi, h, True, lift), 'rib', 208, arm=True)
    # Turn the cut edge in toward the arm. The sleeve is not a single sheet.
    phi, k = _grid(0, 1, 5, 56)
    cut.panel(tube(phi, hem-3+2*k, True, 2.25-13*k), 'rib', 222, arm=True, flip=True)


def _button(cut, center, radius, fabric):
    angle = np.linspace(0, 2*PI, 29)[None, :]
    r = radius*np.array([.87, 1., 1., .91, .72, .61, .46, .10, .025])[:, None]
    d = np.array([-1.7, -.3, 1., 1.52, 1.62, .83, .72, .79, .81])[:, None]
    disk = np.stack((r*np.cos(angle), r*np.sin(angle), np.broadcast_to(d, (len(d), 29))), axis=-1)
    cut.panel(disk+center, fabric, 97)
    # A button moves as one piece. Independent 8-bit rounding otherwise
    # shears the tiny central disk when the chest bends.
    anchor = cut.vertices[-1][:1].copy()
    anchor['p'] = center*.001
    _weights(anchor, False)
    for field in ('joint', 'weight'):
        cut.vertices[-1][field] = anchor[field]


def _school(cut):
    # An actual opening in the knitted cardigan frames a second buttoned layer.
    phi, h = _grid(1230, 1520, 55, 64)
    cut.panel(_torso(phi*(.31+.19*_ease(1470, 1520, h)), h, 'school', -6.), 'shirt', 187, closed=False)
    phi, h = _grid(1245, 1491, 40, 8)
    cut.panel(_torso(phi*.017, h, 'school', -4.), 'shirt', 194, closed=False)
    for y in (1306, 1361, 1416, 1470):
        _button(cut, _torso(0., y, 'school', -2.6), 4.7, 'pearl')

    def opening(t):
        return .71*_ease(1240, 1510, t)+.60*_ease(1468, 1520, t)
    phi, h = _grid(945, 1520, 79, 128)
    a = opening(h)
    cut.panel(_torso(PI+phi*(1-a/PI), h, 'school'), 'body', 220, closed=False)
    # Folded stand wraps around the back of the neck to meet the collar tips.
    def fold(a):
        return _neckline(a)+np.stack((2*np.sin(a), 11-6*np.maximum(0., np.cos(a)),
                                      6*np.cos(a)), axis=-1)

    # The stand and both leaves share the same sampled fold, right up to
    # the opening at the throat. The foot of the stand tucks into the shirt.
    angles = np.r_[np.linspace(.044, 1.444, 25), np.linspace(1.444, PI, 25)[1:]]
    angles = np.r_[angles, 2*PI-angles[-2::-1]]
    a, k = np.meshgrid(angles, np.linspace(0, 1, 13))
    base = _torso(a, np.full_like(a, 1509.), 'school', -9.)
    stand = base*(1-k[..., None])+fold(a)*k[..., None]
    cut.panel(stand, 'shirt', 189, closed=False)
    for side in (-1, 1):
        # Rolled plackets rising out of the lower hem into the V.
        u, h = _grid(943, 1519, 86, 10)
        q = (u/PI+1)*.5
        edge = side*(opening(h)-.016+.123*q)
        cut.panel(_torso(edge, h, 'school', 2.4+1.7*np.sin(q*PI)), 'rib', 212,
                  closed=False, flip=side < 0)

    # Turn the collar over the stand and down onto both shoulders. Trace
    # the free edge continuously from one point, around the nape, to the other.
    a, k = np.meshgrid(angles, np.linspace(0, 1, 20))
    q = np.minimum(a, 2*PI-a)
    edge_x = _profile(q, [(.044, 55), (.50, 65), (.97, 89), (1.35, 110),
                          (1.69, 119), (2.2, 98), (2.68, 49), (PI, 0)])
    edge_y = _profile(q, [(.044, 1392), (.50, 1417), (.97, 1474), (1.35, 1511),
                          (1.69, 1522), (2.2, 1521), (2.68, 1514), (PI, 1511)])
    edge_z = _profile(q, [(.044, 143), (.50, 133), (.97, 100), (1.35, 70),
                          (1.69, 24), (2.2, -21), (2.68, -48), (PI, -55)])
    edge = np.stack((np.sign(np.sin(a))*edge_x, edge_y, edge_z), axis=-1)
    bow = np.stack((4*np.sin(a), 4*_ease(.55, 1.44, q), 6*np.cos(a)), axis=-1)
    leaf = edge*(1-k[..., None])+fold(a)*k[..., None]+bow*np.sin(PI*k[..., None])
    cut.panel(leaf, 'shirt', 184, closed=False)
    for y in (996, 1063, 1131, 1198, 1262):
        _button(cut, _torso(.016, y, 'school', 5.1), 7.6, 'button')


def _jersey(cut, style):
    # A constant interval in Y gives a very wide band across the shoulder.
    # Walk the cloth from the neck down each meridian in millimetres instead.
    phi, h = _grid(1520, 1460, 121, 128)
    meridian = _torso(phi, h, style)
    steps = np.linalg.norm(np.diff(meridian, axis=0), axis=2)
    arc = np.vstack((np.zeros_like(steps[0]), np.cumsum(steps, axis=0)))
    width = 19 if style == 'wine' else 16
    offsets = np.linspace(width, 0, 11)
    rows = np.stack([np.interp(offsets, d, h[:, 0]) for d in arc.T], axis=1)
    hem = 949 if style == 'teal' else 928
    t, y = _grid(hem, 1470, 72, 128)
    body = _torso(t, y, style)
    # Both charts share the exact seam, including skin weights.
    t, k = _grid(0, 1, 10, 128)
    shoulder = _torso(t, 1470+k*(rows[0]-1470), style)
    cut.panel(np.vstack((body[:-1], shoulder)), 'body', 213)

    t = phi[:len(rows)]
    strip = _torso(t, rows, style)
    strip[0] = shoulder[-1]
    normal = _unit(np.cross(np.gradient(strip, axis=1), np.gradient(strip, axis=0)))
    normal[:, 0] = normal[:, -1] = _unit(normal[:, 0]+normal[:, -1])
    # Raised knit, shallow stitch channel, then a rolled return into the shirt.
    relief = np.array([0., .95, .62, 1.18, 1.4, 1.53, 1.6, 1.7, 1.8, 1.86, 1.5])
    outer = strip+relief[:, None, None]*normal
    forward = _unit(strip[-1]-strip[-2])
    lip = [strip[-1]+normal[-1]*n+forward*d for n, d in ((.6, .55), (-.5, .45),
                                                         (-1.3, -.3), (-1.55, -1.8))]
    cut.panel(np.vstack((outer, lip)), 'rib', 205)


def _garment(cut, style):
    if style == 'school':
        _school(cut)
    else:
        _jersey(cut, style)
    hem = {'teal': 949, 'wine': 928, 'school': 945}[style]
    phi, h = _grid(hem-1, hem+(38 if style == 'school' else 14), 10, 128)
    k = (h-h.min())/np.ptp(h)
    cut.panel(_torso(phi, h, style, 1.2+.85*np.cos(4*PI*k)), 'rib', 213)
    for side in (-1, 1):
        _arms(cut, style, side)


def _flourish(w, h):
    """Original single-line embroidery on the wine jersey, no font dependency."""
    stitch = Image.new('L', (2*w, 2*h))
    pen = ImageDraw.Draw(stitch)
    path = np.array([[-1., .04], [-.8, .01], [-.69, -.12], [-.60, -.54],
                     [-.63, -.67], [-.69, -.36], [-.7, .22], [-.59, .28],
                     [-.50, -.17], [-.54, -.03], [-.45, .14], [-.38, -.12],
                     [-.32, .11], [-.2, -.16], [-.22, .05], [-.09, .02],
                     [.02, -.16], [.12, -.14], [.05, .55], [.04, .62],
                     [.01, .45], [.19, -.54], [.25, -.66], [.19, -.36],
                     [.17, .10], [.21, .08], [.3, -.18], [.34, .10],
                     [.44, .09], [.68, -.08], [1., -.1]])
    trace = [((.5+.093*x)*2*w, (.272+.032*y)*2*h) for x, y in path]
    pen.line(trace, fill=252, width=4, joint='curve')
    pen.line([(w*.871, h*.567), (w*1.083, h*.552)], fill=200, width=2)
    return np.asarray(stitch.resize((w, h), Image.Resampling.LANCZOS), dtype=float)/255


def _weave(style, name, w, h, seed):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[:h, :w]
    u, v = x/(w-1), y/(h-1)
    def grain(scale):
        samples = rng.normal(0, 1, (max(2, h//scale), max(2, w//scale))).astype('f4')
        return np.asarray(Image.fromarray(samples).resize((w, h), Image.Resampling.BICUBIC))
    rough, fuzz = grain(38), grain(3)
    fine = rng.normal(0, 1, (h, w))
    if name == 'skin':
        elbow = np.exp(-((v-.39)/.088)**2)*np.maximum(np.cos(2*PI*u), 0)
        veins = np.exp(-((u-.34-.052*np.sin(v*8))/.012)**2)*_ease(.4, .88, v)
        skin = np.array([204, 157, 143])+rough[..., None]*[3., 3., 2.]
        skin -= elbow[..., None]*[9, 21, 18]+veins[..., None]*[7., 1., -1.]
        freckles = np.maximum(fuzz-1.65, 0.)
        return skin+(fine*2+fuzz*2-20*freckles)[..., None], .019*fine+.029*fuzz+.06*veins
    if name in ('button', 'pearl'):
        base = (36, 42, 52) if name == 'button' else (175, 194, 211)
        pits = np.exp(-((v-.195)/.055)**2)*np.maximum(0, np.cos(8*PI*u))**3
        return np.array(base)+(rough*4+fine-26*pits)[..., None], -.24*pits+.018*fuzz

    tone = np.array((110, 162, 206) if name == 'shirt' else PALETTE[style], dtype=float)
    if name == 'rib':
        tone *= .82
        knit = np.cos(x*1.07+.18*np.sin(y*1.18))
    elif name == 'shirt':
        knit = np.cos((x+y)*1.36)*np.cos(.86*y)
    elif style == 'school':
        knit = np.sin(y*1.52+.93*np.abs(np.sin(x*.80)))*np.cos(x*.75)
    else:
        knit = np.sin(x*1.49+.4*np.cos(y*1.15))*np.cos(y*.88)
    seam = np.exp(-((v-.95)/.008)**2)*(.6+.4*np.cos(1.4*x))
    dye = 1+.025*rough+.02*fuzz+.024*fine+.026*knit-.055*seam
    relief = .085*knit+.047*fuzz+.035*fine+.18*seam
    if name == 'body':
        # Double-needle side seams. The front of the cardigan opens on U=0.
        near = np.abs(np.abs(u-.5)-.25)
        lines = np.exp(-((near-.004)/.0015)**2)
        relief += lines*(.15+.045*np.sin(.95*y))
        dye += .05*lines-.075*np.exp(-(near/.002)**2)
    rgb = tone*dye[..., None]
    if name == 'body' and style == 'wine':
        thread = _flourish(w, h)
        rgb += (np.array([235, 207, 198])-rgb)*thread[..., None]
        relief += .26*thread
    return rgb, relief


def _paint(style, color, normal):
    for i, (name, rect) in enumerate(CHARTS.items()):
        if name in ('button', 'pearl', 'shirt') and style != 'school':
            continue
        if name == 'skin' and style == 'school':
            continue
        def box(image):
            return tuple(round(f*k) for f, k in zip(rect, image.size*2))
        x, y, r, b = box(color)
        rgb, height = _weave(style, name, r-x, b-y, 35040+i)
        nx, ny, nr, nb = box(normal)
        small = Image.fromarray(height.astype('f4')).resize((nr-nx, nb-ny), Image.Resampling.BICUBIC)
        dy, dx = np.gradient(np.asarray(small))
        n = _unit(np.stack((-dx, -dy, np.ones_like(dx)), axis=-1))
        for image, u, v, tile in ((color, x, y, rgb), (normal, nx, ny, 127.5*(n+1))):
            # Bleed into the free border for the first mip levels.
            margin = 5 if image is color else 3
            data = np.clip(np.rint(tile), 0, 255).astype('u1')
            patch = np.pad(data, ((margin, margin), (margin, margin), (0, 0)), mode='edge')
            image.paste(Image.fromarray(patch), (u-margin, v-margin))


def build(style, vertices, triangles, color, normal):
    if style not in PALETTE:
        raise ValueError('Unknown Utug outfit '+str(style))
    cut = _Cut(vertices, triangles)
    _garment(cut, style)
    _paint(style, color, normal)
    return np.concatenate(cut.vertices), np.concatenate(cut.triangles), color, normal
