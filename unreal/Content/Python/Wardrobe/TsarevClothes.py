"""Three original cuts for the Tsarev body section in hero.rig (metres).

Use the stock armature, shoes, trousers, hands and skin at the neckline.
The new panels occupy the old outerwear, collar and undershirt UV islands.
The red vertex channel is roughness in the UE body material.
"""
import numpy as np
from PIL import Image, ImageDraw

_TORSO = (10, 10, 968, 596)
_LINER = (540, 920, 642, 382)
_SLEEVE = (538, 1330, 612, 308)
_ARM = (1178, 1330, 612, 308)


def _unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1.e-12)


def _smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def _bell(x, scale):
    return np.exp(-np.square(x/scale))


def _profile(q, rows):
    knots, *cols = np.array(rows, dtype=float).T
    return [np.interp(q, knots, values) for values in cols]


def _weights(points, side):
    x, y, _ = points.T
    if side:
        # P35H shoulder, upper arm, elbow and carpus. The inner shoulder
        # stays against the chest even when the actor raises the elbow.
        shoulder = 5 if side > 0 else 9
        upper = _smooth(1.031, 1.178, y)
        back = _smooth(1.23, 1.49, y)*(.20+.75*_smooth(.236, .132, side*x))
        wrist = 1.-_smooth(.772, .888, y)
        bone = np.array([2, shoulder, shoulder+1, shoulder+2])
        values = np.stack((back, upper-back, 1.-upper-wrist, wrist), axis=1)
    else:
        # Blend out the leg at the belt. Match the spine and collar of
        # the underlying shirt, with each shoulder tracking its own arm.
        hip = .60*(1.-_smooth(.88, 1.03, y))*_smooth(.01, .14, abs(x))
        low = 1.-_smooth(.89, 1.155, y)
        high = _smooth(1.088, 1.30, y)
        side_arm = .52*_smooth(.136, .209, abs(x))*_smooth(1.235, 1.43, y)
        neck = .24*_smooth(1.425, 1.518, y)*(1.-_smooth(.080, .15, abs(x)))
        extra = np.where(y<1.1, np.where(x>0, 13, 17),
                         np.where(side_arm>neck, np.where(x>0, 5, 9), 3))
        amount = np.maximum.reduce((hip, neck, side_arm))
        bone = np.stack((np.zeros(len(x)), np.ones(len(x)), 2.*np.ones(len(x)), extra), axis=1)
        values = np.stack((low, 1.-low-high, high, amount), axis=1)
        values[:, :3] *= (1.-amount[:, None])
    # Quantise as cumulative fractions so every skinned vertex totals 255.
    ends = np.rint(255.*np.cumsum(np.clip(values, 0., 1.), axis=1))
    return bone, np.diff(ends, axis=1, prepend=0.)


class _Cut:
    def __init__(self, vertices, triangles, size):
        k = vertices['color'][:, 0]
        # The shirt shares its roughness with the two jean legs.
        remove = (k == 143) | (k == 242) | ((k == 230) & (vertices['uv'][:, 0] < .60))
        if len(vertices) != 15519 or remove.sum() != 7551+1003+1320:
            raise ValueError('Expected the original P35H Tsarev body')
        kept = ~remove
        self.parts = [vertices[kept]]
        self.faces = [(kept.cumsum()-1)[triangles[kept[triangles].all(axis=1)]]]
        self.count = int(kept.sum())
        self.size = np.array(size)

    def panel(self, p, rect, roughness, side=0, closed=True):
        rows, cols, _ = p.shape
        grid = np.arange(rows*cols).reshape(rows, cols)
        # U along a ring, V up the garment. Duplicate seam vertices, but
        # use periodic differences on either side for exactly shared normals.
        du = np.gradient(p, axis=1)
        if closed:
            p[:, -1] = p[:, 0]
            du[:, -1] = du[:, 0] = p[:, 1]-p[:, -2]
        dv = np.gradient(p, axis=0)
        n = _unit(np.cross(du, dv))
        u, v = np.meshgrid(np.linspace(0., 1., cols), np.linspace(0., 1., rows))
        left, top, width, height = rect
        # Sleeves are laid out sideways in the former collar strip.
        a, b = (v, 1.-u) if side else (u, 1.-v)
        data = np.zeros(rows*cols, self.parts[0].dtype)
        data['p'] = p.reshape(-1, 3)
        data['n'] = n.reshape(-1, 3)
        data['t'] = _unit(dv if side else du).reshape(-1, 3)
        data['sign'] = 1. if side else -1.
        data['uv'] = np.stack((left+width*a, top+height*b), axis=-1).reshape(-1, 2)/self.size
        data['color'][:, 0] = np.broadcast_to(roughness, (rows, cols)).ravel()
        data['color'][:, 3] = 255
        data['joint'], data['weight'] = _weights(data['p'].astype(float), side)
        a, b = grid[:-1, :-1].ravel(), grid[1:, :-1].ravel()
        self.faces.append(self.count+np.column_stack((a, a+1, b, a+1, b+1, b)).reshape(-1, 3))
        self.parts.append(data)
        self.count += len(data)


def _torso(cut, style, liner=False):
    # Rest silhouette through the hip, relaxed waist, ribs, shoulders
    # and crew neck. The collar descends further under the chin.
    jacket = style == 'plaid' and not liner
    sport = style == 'sport'
    u, q = np.meshgrid(np.linspace(0., 1., 89), np.linspace(0., 1., 68))
    y, rx, front, rear, drop = _profile(q, [
        (0., .900, .184, .177, -.122, 0.),
        (.055, .934, .183, .174, -.121, 0.),
        (.18, 1.01, .173, .172, -.107, 0.),
        (.31, 1.09, .162, .171, -.098, 0.),
        (.52, 1.218, .172, .179, -.106, 0.),
        (.70, 1.328, .191, .168, -.124, 0.),
        (.81, 1.395, .210, .152, -.121, .005),
        (.89, 1.449, .210, .134, -.104, .017),
        (.93, 1.488, .189, .118, -.088, .037),
        (.96, 1.514, .156, .108, -.076, .056),
        (.98, 1.529, .112, .102, -.057, .078),
        (1., 1.542, .079, .098, -.040, .099)])
    if jacket:
        # Open plackets taper towards the lower buttons.
        gap = .144+.13*q+.26*_smooth(.64, .99, q)
        theta = gap + u*(2.*np.pi-2.*gap)
        y -= .042*(1.-q)
    else:
        theta = (2.*u-1.)*np.pi
    sn, cs = np.sin(theta), np.cos(theta)
    seam = np.minimum(u, 1.-u) if jacket else abs(u-.5)
    y -= drop*np.maximum(cs, 0.)**2
    y += .005*np.sin(3.*theta+.7)*(1.-q)**4
    fold = (.0036*np.sin(14.*theta+.8*np.sin(8.*q+theta)) +
            .0024*np.cos(8.*theta+5.*q))*(1.-q)**1.7
    # Diagonal tension from the waistband and under the arms.
    for level, slope, width, amount in ((.12, .038, .022, .005), (.205, -.045, .026, .0042),
                                         (.31, -.075, .031, .003), (.71, .095, .023, .004)):
        d = q-level-slope*sn-.018*np.sin(5.*theta+level*18.)
        fold += amount*(_bell(d, width)-.6*_bell(d-width*1.3, width))*(.23+.77*sn**2)
    fold += .0022*_bell(q-.026, .012)+.0024*_bell(q-.976, .012)
    roughness = np.full(q.shape, 216 if not jacket else 195)
    if sport:
        fold += .002-.012*(1.-_smooth(.055, .105, q))+.004*_bell(q-.10, .024)
        fold += .004*_bell(seam, .006)
        roughness[:] = 151
        roughness[seam<.007] = 95
    if jacket:
        fold += .013+.006*_bell(seam-.012, .01)
        # Padded breast pocket flaps above the two stitched panels.
        pocket = _smooth(.029, .035, seam)*(1.-_smooth(.137, .144, seam))
        fold += pocket*(.003*_smooth(.48, .50, q)*(1.-_smooth(.68, .70, q))+
                        .005*_smooth(.642, .65, q)*(1.-_smooth(.68, .70, q)))
        roughness[seam<.013] = 112
    if liner:
        fold -= .005*(1.-_smooth(.9, 1., q))
    x = (rx+fold)*sn
    if sport:
        x -= .010*sn**3*_bell(y-1.18, .09)
    if style == 'plaid':
        # Take in both layers at the side seams below the armhole.
        # The open front, pockets and shoulder attachment keep their depth.
        x -= .016*sn**5*(1.-_smooth(1.14, 1.31, y))
        x -= .007*sn**3*(1.-_smooth(.87, .95, y))
    z = (front+rear)*.5+((front-rear)*.5+fold)*cs*(1.+.23*sn**2)
    p = np.stack((x,y,z), axis=-1)
    cut.panel(p, _LINER if liner else _TORSO, roughness, closed=not jacket)
    if sport or jacket:
        # Separate standing collar with a rolled return.
        v = np.linspace(0., 1., 11)[:, None]
        t = theta[-1:]
        rise = .021+.024*np.maximum(np.cos(t), 0.)
        if sport:
            radius = .003*np.sin(np.pi*v)-.004*v
            elevation = rise*np.sin(v*1.78)
        else:
            # Stand up from the neckline, then turn over towards the shoulders.
            radius = .016*_smooth(.20, .65, v)+.014*_smooth(.58, 1., v)
            elevation = rise*np.sin(v*3.06)-.022*_smooth(.61, 1., v)
        collar = p[-1:]+np.stack((radius*np.sin(t), elevation, radius*np.cos(t)), axis=-1)
        cut.panel(collar, (20, 643, 940, 68), 183 if sport else 174, closed=not jacket)


def _forearm(cut, p, side):
    """Join the open 20-edge P35H wrist directly to the 40-edge arm."""
    hand = cut.parts[0]
    x, y, _ = hand['p'].T
    rim = hand[(hand['color'][:, 0] == 128) & (side*x > .12) & (y > .862) & (y < .88)]
    # The hand has a duplicated vertex at its UV seam. Order the physical
    # ring like the sleeve, starting on the inside of the wrist.
    _, keep = np.unique(rim['p'], axis=0, return_index=True)
    if len(keep) != 20:
        raise ValueError('Unexpected Tsarev wrist boundary')
    rim = rim[keep]
    x, _, z = rim['p'].T
    angle = np.arctan2(x-.185*side, z-.015) + side*np.pi*.5
    order = np.argsort((angle+np.pi/20) % (2*np.pi))
    rim = rim[np.r_[order, order[0]]]

    # Extend each edge along the hand tangent before rounding into the
    # muscle. Midpoints guide the new rings but do not split the hand mesh.
    def refine(a):
        return np.interp(np.arange(41)*.5, np.arange(21), a)

    base = np.stack([refine(a) for a in rim['p'].T], axis=-1)
    n = rim['n'].astype(float)
    along = _unit([0., 1., 0.]-n*n[:, 1:2])
    flow = np.stack([refine(a) for a in along.T], axis=-1)
    distance = p[:, :, 1]-.868
    ease = _smooth(0., .054, distance)
    start = base + flow*distance[..., None]
    p = start + (p-start)*ease[..., None]

    # Duplicate the exact rim for the arm UV island. Keeping the hand's
    # original joint indices and byte weights prevents gaps in any pose.
    left, top, width, height = _ARM
    rim['uv'] = np.column_stack((np.full(21, left), np.linspace(top+height, top, 21)))/cut.size
    rim['t'] = along
    rim['sign'] = 1.
    first = cut.count
    cut.parts.append(rim)
    cut.count += len(rim)
    a = first+np.arange(20)
    b = cut.count+2*np.arange(20)
    cut.faces.append(np.column_stack((a, a+1, b+1, a, b+1, b, a+1, b+2, b+1)).reshape(-1, 3))

    step = width/len(p)
    cut.panel(p[1:], (left+step, top, width-step, height), 133, side)
    # Transfer the asymmetric carpal blend to the first rings, then fade to
    # full forearm influence. Leave elbow and upper-arm weights untouched.
    joint = 7 if side > 0 else 11
    wrist = refine(np.where(rim['joint'] == joint, rim['weight'], 0).sum(axis=1))
    w = cut.parts[-1]['weight'].reshape(len(p)-1, 41, 4)
    blend = np.rint(wrist*(1.-_smooth(0., .044, distance[1:])))
    near = distance[1:] < .044
    w[..., 2][near] = 255-blend[near]
    w[..., 3][near] = blend[near]


def _sleeve(cut, style, side, skin=False):
    north = style == 'north'
    u, q = np.meshgrid(np.linspace(0., 1., 41 if skin else 37), np.linspace(0., 1., 35 if skin or north else 61))
    theta = (2*u-1.)*np.pi+side*np.pi*.5
    sn, cs = np.sin(theta), np.cos(theta)
    if skin:
        # Forearm tapers at the wrist, broadens below the elbow and
        # narrows at the joint. It ends under the rolled cotton hem.
        y, cx, cz, rx, rz = _profile(q, [
            (0., .868, .185, .015, .024, .028), (.055, .891, .187, .013, .027, .032),
            (.16, .930, .191, .010, .032, .039), (.39, 1.015, .195, .004, .042, .051),
            (.55, 1.071, .195, -.002, .043, .049), (.64, 1.108, .195, -.011, .036, .044),
            (.72, 1.145, .195, -.008, .041, .049), (.90, 1.229, .194, -.005, .047, .057),
            (1., 1.274, .192, -.008, .046, .054)])
        bump = .0026*np.cos(3*theta+2.*q)*np.sin(q*np.pi)
        bump += .004*_bell(q-.62, .046)*np.maximum(-cs, 0.)
    else:
        start = 1.212 if north else .809
        y = start+(1.483-start)*q
        cx, cz, rx, rz = _profile(y, [
            (.809, .184, .013, .036, .045), (.852, .186, .012, .038, .046),
            (.874, .188, .010, .046, .056), (1., .193, .003, .051, .062),
            (1.108, .194, -.006, .049, .059), (1.25, .195, -.006, .055, .069),
            (1.35, .192, -.009, .058, .081), (1.405, .185, -.010, .061, .086),
            (1.44, .177, -.008, .060, .077), (1.462, .164, -.007, .053, .061),
            (1.483, .121, -.006, .029, .034)])
        bump = .0022*np.sin(theta*7. + q*6.)*np.sin(np.pi*q)
        if north:
            bump += .0037*_bell(q-.04, .025)+.0027*_bell(q-.65, .05)*cs
            y += .009*side*sn*(1.-q)**2
            roughness = 215
        else:
            cuff = _smooth(.065, .112, q)
            bump += .004*_bell(q-.064, .024)
            if style == 'plaid':
                bump += .008*cuff
                # Ease the padded inner elbow without shifting the outer silhouette.
                inset = .016*_smooth(.83, .925, y)*(1.-_smooth(1.145, 1.30, y))
                cx += .5*inset
                rx -= .5*inset
            for height, amp, slope in ((.91, .0046, -.025), (.974, .0035, .032),
                                      (1.073, .005, -.026), (1.118, .005, .031),
                                      (1.177, .004, .035), (1.31, .0036, -.044)):
                d = y-height+slope*np.sin(theta+.53*side)
                bump += amp*(_bell(d, .014)-.55*_bell(d-.019, .015))*cuff
            roughness = 155 if style == 'sport' else 193
    p = np.stack((side*cx+(rx+bump)*sn, y, cz+(rz+bump)*cs), axis=-1)
    if skin:
        _forearm(cut, p, side)
    else:
        cut.panel(p, _SLEEVE, roughness, side)


def _polar_print():
    """Hand-lettered screen print. No system fonts or external graphics."""
    image = Image.new('L', (912, 824))
    pen = ImageDraw.Draw(image)

    def stroke(path, width=2, ink=255):
        pts = [(round(x*4), round(y*4)) for x,y in path]
        pen.line(pts, ink, width=round(width*4), joint='curve')

    def patch(coords, ink=255):
        pen.polygon([(round(x*4), round(y*4)) for x,y in coords], ink)

    # A compass rose, the polar circle and a ragged ridge above the fjord.
    pen.arc((302, 16, 610, 326), 198, 343, 255, 8)
    patch([(114, 0), (117, 17), (132, 20), (117, 22), (114, 34), (111, 22),
           (96, 20), (111, 17)])
    patch([(114, 6), (114, 20), (111, 18)], 0)
    for x, y, h in ((65, 25, 5), (84, 14, 3), (155, 21, 4), (170, 32, 3)):
        stroke([(x-h, y), (x+h, y)], 1.2)
        stroke([(x, y-h), (x, y+h)], 1.2)
    glyphs = {
        'M': [[(0, 38), (0, 0), (10, 25), (20, 0), (20, 38)]],
        'U': [[(0, 0), (0, 31), (3, 36), (10, 38), (17, 36), (20, 31), (20, 0)]],
        'R': [[(0, 38), (0, 0), (14, 0), (20, 5), (20, 14), (15, 19), (0, 19)],
              [(9, 19), (21, 38)]],
        'A': [[(0, 38), (9, 0), (12, 0), (21, 38)], [(4, 26), (17, 26)]],
        'N': [[(0, 38), (0, 0), (20, 38), (20, 0)]],
        'S': [[(19, 6), (15, 1), (6, 1), (0, 6), (0, 13), (19, 25),
               (19, 32), (14, 37), (5, 37), (0, 32)]],
        'K': [[(0, 0), (0, 38)], [(20, 0), (1, 21), (20, 38)]]}
    for i, ch in enumerate('MURMANSK'):
        for path in glyphs[ch]:
            stroke([(5+28*i+x, 42+y+.0006*(28*i-98)**2) for x, y in path], 4.8)
    patch([(9,142), (32,121), (48,125), (69,102), (80,112), (108,86), (119,95),
           (126,93), (157,122), (177,105), (193,128), (204,130), (221,142)])
    patch([(58,122), (69,105), (82,116), (108,90), (119,99), (126,97),
           (146,119), (123,106), (126,113), (110,100), (116,114), (98,107),
           (84,130), (86,118), (70,112)], 0)
    patch([(167,117), (177,108), (189,128), (176,118), (172,123)], 0)
    for x, y, height in ((30,155,53), (51,158,37), (16,151,32),
                         (197,155,55), (210,149,34), (179,156,29)):
        stroke([(x,y), (x,y-height)], 2.2)
        for k in range(6):
            w = height*(.06+.034*k)
            b = y-height+(k*.125+.21)*height
            patch([(x-w,b), (x,b-height*.25), (x+w,b), (x,b-3.)])
    for i in range(7):
        x = 24+i*11
        stroke([(x,145+4*i), (109-i*4,145+4*i)], 1.6 if i%2 else 2.)
        stroke([(121-i*3,145+4*i), (228-x,145+4*i)], 1.6)
    stroke([(64,182), (99,182)], 1.5)
    stroke([(129,182), (164,182)], 1.5)
    stroke([(114,171), (114,196)], 2.)
    stroke([(110,176), (118,176)], 2.)
    stroke([(104,185), (107,192), (114,195), (121,192), (124,185)], 2.)
    return np.asarray(image.resize((228,206), Image.Resampling.LANCZOS), dtype=np.float32)/255.


def _mix(rgb, mask, dye):
    rgb += np.clip(mask[..., None], 0., 1.)*(np.asarray(dye, dtype=np.float32)-rgb)


def _grain(rng, w, h, sx, sy):
    # Interpolate dye variation at a given warp/weft scale, in atlas pixels.
    n = rng.standard_normal((max(2, round(h/sy)), max(2, round(w/sx))), dtype=np.float32)
    return np.asarray(Image.fromarray(n).resize((w,h), Image.Resampling.BICUBIC))


def _place(color, normal, rect, dye, height):
    x,y,w,h = rect
    rgb = np.clip(np.rint(dye), 0, 255).astype('u1')
    # Match texel centres in the half-size normal map. It has its own apron.
    bump = height.reshape(h//2,2,w//2,2).mean(axis=(1,3))
    dy, dx = np.gradient(bump)
    n = _unit(np.stack((-dx,-dy,np.ones_like(dx)), axis=-1))
    maps = [rgb, np.rint(127.5+127.5*n).astype('u1')]
    for i, (texture, patch) in enumerate(zip((color,normal), maps), 1):
        pad = 6//i
        texture.paste(Image.fromarray(np.pad(patch, ((pad,pad),(pad,pad),(0,0)), 'edge')),
                      (rect[0]//i-pad, rect[1]//i-pad))


def _fabric(color, normal, rect, style, piece, rng):
    w,h = rect[2:]
    y,x = np.indices((h,w), dtype=np.float32)
    length = x if piece == 'sleeve' else h-y
    across = y-h*.5 if piece == 'sleeve' else x-w*.5
    noise = rng.standard_normal((h,w), dtype=np.float32)
    slub = _grain(rng,w,h,6.,1.6)
    dye = _grain(rng,w,h,27.,17.)
    twill = np.sin(x*1.57+y*1.1+slub*.2)
    height = .105*noise+.13*twill+.14*slub
    if piece == 'skin':
        rgb = np.full((h,w,3), (195.,147.,128.), dtype=np.float32)
        rgb += (3.1*noise+2.4*dye+1.8*slub)[...,None]
        redness = _bell(x-.62*w, 41.)*(.3+.7*_bell(y-h*.5, 42.))
        _mix(rgb, redness*.28, (167,95,83))
        # Scattered freckles and short tapered hairs along the forearm.
        ink = Image.new('L', (w,h))
        pen = ImageDraw.Draw(ink)
        for sx,sy in rng.integers((12,2), (w-10,h-2), size=(490,2)):
            pen.line((sx,sy,sx-int(rng.integers(3,10)),sy+int(rng.integers(-3,4))),
                     int(rng.integers(12,62)), 1)
        _mix(rgb, np.asarray(ink, dtype=float)/255., (78,54,47))
        height *= .42
    elif piece == 'collar' or piece == 'liner':
        base = (37,42,44) if piece == 'liner' else (32,38,47) if style == 'sport' else (78,67,49)
        rgb = np.full((h,w,3), base, dtype=np.float32)
        ribs = np.cos(1.28*x) if piece=='collar' else twill
        rgb += (2.*noise+2.2*dye+4.*ribs+2.*slub)[...,None]
        height += .28*ribs
        if style == 'sport':
            teeth = _smooth(4.,2.8,abs(across))*((length+2.*(across>0))%4.<2.8)
            _mix(rgb, teeth, (123,130,133))
            height += .67*teeth
    elif style == 'north':
        rgb = np.full((h,w,3), (167,166,168), dtype=np.float32)
        rgb += (5.8*noise+1.6*dye+9.*slub+2.3*twill)[...,None]
        if piece == 'chest':
            ink = _polar_print()
            left,top = w//2-ink.shape[1]//2, 109
            region = np.s_[top:top+ink.shape[0],left:left+ink.shape[1]]
            _mix(rgb[region], ink*(.93+.055*slub[region]), (27,32,44))
            height[region] += ink*.16
            collar = _smooth(18.,14.,y)
            _mix(rgb, collar, (144,143,147))
            height += collar*.4*np.cos(1.2*x)
            height -= _bell(y-18.,1.6)*.65
    elif style == 'plaid':
        # Weave two dyed yarn systems. The wide sett stays legible across
        # both sleeve seams, pocket flaps are cut on the bias.
        a,b = across.copy(),length.copy()
        border = w*.5-abs(across) if piece=='chest' else None
        if piece == 'chest':
            flap = (border>.030*w)&(border<.14*w)&(b>.645*h)&(b<.70*h)
            a[flap],b[flap] = (a[flap]+b[flap])*.707,(b[flap]-a[flap])*.707
        def thread(t):
            d = abs((t+77.)%154.-77.)
            return np.where(d<3., 0, np.where(d<6., 1, np.where(d<35., 2,
                            np.where(d<40., 0, np.where(d<46., 1, 3)))))
        palette = np.array([(47,45,36),(171,146,101),(83,86,56),(192,167,122)], dtype=np.float32)
        u = palette[thread(a)]
        v = palette[thread(b)]
        rgb = .5*(u+v)+.11*twill[...,None]*(u-v)
        rgb += (5.*noise+3.*dye+4.*slub)[...,None]
        if piece == 'chest':
            leather = (border<.014*w) | ((abs(border-.085*w)<.012*w)&(abs(length-.651*h)<.022*h))
            _mix(rgb, leather.astype(float), (67,46,32))
            height += .6*leather
            for edge in (.031,.140):
                d = abs(border-edge*w)
                stitches = _bell(d,1.6)*((length%5.)<3.)*(length>.488*h)*(length<.702*h)
                _mix(rgb, stitches*.65, (201,175,134))
                height += stitches*.43
            for level in (.49,.645,.70):
                d = abs(length-level*h)
                seam = _bell(d,2.)*(border>.029*w)*(border<.142*w)
                _mix(rgb, seam*.57, (34,30,20))
                height -= seam*.85
            for amp,rad in ((1.,9.),(.88,6.)):
                dis = np.hypot(border-.085*w, length-.651*h)
                _mix(rgb, amp*_smooth(rad+1,rad-1,dis), (29,27,23) if rad==9 else (145,124,84))
                height += _bell(dis-rad,1.8)*.68
        else:
            _mix(rgb, _smooth(47.,40.,length), (72,57,41))
    else:
        rgb = np.full((h,w,3), (27,35,47), dtype=np.float32)
        rgb += (1.8*noise+1.8*dye+1.2*slub+2.4*twill)[...,None]
        if piece == 'sleeve':
            band = _smooth(8.4,6.6,abs(abs(across)-13.))*_smooth(42.,50.,length)
            _mix(rgb, band, (225,222,207))
            height += .49*band
        else:
            # A piping line on a cut yoke. The zipper teeth are staggered.
            band = _bell(length-398.+.075*abs(across), 3.)
            _mix(rgb, band, (191,200,201))
            tape = _smooth(11.,8.,abs(across))
            _mix(rgb, tape, (16,19,25))
            teeth = _smooth(3.9,2.8,abs(across))*((length+2.*(across>0))%4.<2.8)
            _mix(rgb, teeth, (123,130,133))
            height += .35*tape+.67*teeth+.38*band
            pocket = _bell(abs(across)-144.+.27*(length-122.), 4.)*_smooth(61.,69.,length)*(1.-_smooth(175.,183.,length))
            _mix(rgb, pocket, (9,12,17))
            height -= pocket*1.4
            # Metal zip pull against the dark tape.
            tab = _smooth(5.8,4.4,abs(across-2.))*_smooth(50.,47.,y)*_smooth(20.,23.,y)
            slot = _smooth(2.9,1.7,abs(across-2.))*_smooth(46.,43.,y)*_smooth(34.,36.,y)
            _mix(rgb, tab-slot, (170,170,160))
            height += (tab-slot)*1.3
        rib = _smooth(51.,39.,length)
        _mix(rgb, rib, (24,28,34))
        height += .28*rib*np.sin(across*1.35)
    if piece in ('chest','sleeve'):
        for at in (10,16):
            seam = _bell(length-at,1.4)
            height += .48*seam
            _mix(rgb, seam*.22, (25,23,24))
            _mix(rgb, seam*((across%5)<3)*.34, (204,197,165))
    _place(color, normal, rect, rgb, height)


def _track_pants(cut, color, normal, rng):
    # The two jean islands are rotated in the source. Project the same
    # outseam onto each leg in bind space, then bake into the original UVs.
    rect = (1456, 612, 760, 556)
    w,h = rect[2:]
    vertices = cut.parts[0]
    faces = cut.faces[0]
    keep = vertices['color'][:, 0] == 230
    vertices['color'][keep,0] = 163
    uv = vertices['uv']*cut.size-rect[:2]
    band = np.zeros((h,w), dtype=np.float32)
    for f in faces[keep[faces[:,0]]]:
        a,b,c = uv[f]
        ab,ac = b-a,c-a
        det = ab[0]*ac[1]-ab[1]*ac[0]
        if abs(det)<1.e-6:
            continue
        x0,y0 = np.maximum(0, np.floor(uv[f].min(0)).astype(int))
        x1,y1 = np.minimum((w,h), np.ceil(uv[f].max(0)).astype(int))
        v,u = np.mgrid[y0:y1,x0:x1]
        x,y = u+.5-a[0],v+.5-a[1]
        s,t = (x*ac[1]-y*ac[0])/det,(y*ab[0]-x*ab[1])/det
        inside = (s>=0.)&(t>=0.)&(s+t<=1.)
        pos = np.column_stack((1.-s[inside]-t[inside],s[inside],t[inside])) @ vertices['p'][f]
        xx,yy,zz = pos.T
        seam = np.interp(yy, [.08,.19,.36,.41,.56,.73,.89,1.],
                        [.003,-.018,-.029,-.028,.002,.029,.034,.025])
        thick = _smooth(.010,.007,abs(abs(zz-seam)-.014))
        band[v[inside],u[inside]] = thick*_smooth(.116,.143,abs(xx))
    grain = _grain(rng,w,h,1.8,3.)
    height = .14*grain+.46*band+.07*rng.standard_normal((h,w))
    rgb = np.full((h,w,3), (24,31,43), dtype=np.float32)
    _mix(rgb, band, (216,216,205))
    rgb += (2.2*grain+1.8*_grain(rng,w,h,14.,21.))[...,None]
    _place(color, normal, rect, rgb, height)


def build(style, vertices, triangles, color, normal):
    """Replace clothing on one copy of Tsarev. Leave all other rig sections intact."""
    if style not in ('north', 'sport', 'plaid'):
        raise ValueError(f'Unknown Tsarev outfit {style!r}')
    if color.size != (2240,1648) or normal.size != (1120,824):
        raise ValueError('Unexpected Tsarev atlas size')
    cut = _Cut(vertices, triangles, color.size)
    rng = np.random.default_rng(3514)
    if style == 'sport':
        _track_pants(cut, color, normal, rng)
    if style == 'plaid':
        _torso(cut, style, liner=True)
        _fabric(color, normal, _LINER, style, 'liner', rng)
    _torso(cut, style)
    _fabric(color, normal, _TORSO, style, 'chest', rng)
    _fabric(color, normal, _SLEEVE, style, 'sleeve', rng)
    if style == 'north':
        _fabric(color, normal, _ARM, style, 'skin', rng)
    else:
        _fabric(color, normal, (20,643,940,68), style, 'collar', rng)
    for side in (-1, 1):
        _sleeve(cut, style, side)
        if style == 'north':
            _sleeve(cut, style, side, skin=True)
    return np.concatenate(cut.parts), np.concatenate(cut.faces).astype(triangles.dtype), color, normal
