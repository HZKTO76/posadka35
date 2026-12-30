"""Original stills for the projector in Two Keys. Blender 4.3, no imported assets.

From unreal/ with bpy installed:
  python -B Tests/ProjectorFilm.py Content/PosadkaStory/Projector
In Blender:
  blender -b -P Tests/ProjectorFilm.py -- Content/PosadkaStory/Projector
"""
import argparse
from collections import defaultdict
from math import cos, sin, pi, exp, hypot, sqrt
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view


# ID suffix, centre of impact in door space,
# radius, depth, angle and linear paint reflectance. Metres throughout.
DUPLICATE = ('5872', 1.05, 2.34, .83, .194, -.52, (.156, .052, .032))
TAKES = (
    ('5827', -.72, 2.65, .67, .119, .87, (.185, .063, .041)),
    ('5873', .53, 2.32, .69, .130, -.36, (.146, .045, .035)),
    DUPLICATE,
    ('5572', 1.06, 1.94, .52, .122, .19, (.192, .068, .036)),
    ('5877', -1.10, 3.02, .60, .151, -.65, (.134, .049, .032)),
    ('5972', .94, 2.59, .71, .127, .88, (.164, .062, .044)),
    DUPLICATE,
    ('5672', -.73, 2.15, .76, .159, .42, (.157, .043, .035)))
SHIFTS = (.06, -.25, -.24, .17, -.07, .21, .26, -.28)


def material(name, rgb, metal=.0, rough=.5, paint=False, seed=0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    graph = mat.node_tree
    node, link = graph.nodes.new, graph.links.new
    bs = graph.nodes['Principled BSDF'].inputs
    bs['Metallic'].default_value = metal
    bs['Roughness'].default_value = rough
    coord = node('ShaderNodeTexCoord').outputs['Object']

    if seed:
        shift = node('ShaderNodeVectorMath')
        shift.operation = 'ADD'
        shift.inputs[1].default_value = (seed/75., 0., seed/352.)
        link(coord, shift.inputs[0])
        coord = shift.outputs[0]

    def noise(scale, detail, stretch=None):
        basis = coord
        if stretch:
            m = node('ShaderNodeVectorMath')
            m.operation = 'MULTIPLY'
            m.inputs[1].default_value = stretch
            link(coord, m.inputs[0])
            basis = m.outputs[0]
        n = node('ShaderNodeTexNoise')
        n.inputs['Scale'].default_value = scale
        n.inputs['Detail'].default_value = detail
        n.inputs['Roughness'].default_value = .7
        link(basis, n.inputs[0])
        return n.outputs['Fac']

    def calc(mode, x, y):
        n = node('ShaderNodeMath')
        n.operation = mode
        for entry, socket in zip((x,y),n.inputs):
            if isinstance(entry, (float,int)):
                socket.default_value = entry
            else:
                link(entry, socket)
        return n.outputs[0]

    def colour(a):
        return tuple(min(1., v*a) for v in rgb)+(1.,)
    grain = noise(112., 2.)
    bands = noise(2.6, 5., (4., 2., .52) if paint else None)
    variable = calc('MULTIPLY', bands, 2.1)
    mix = node('ShaderNodeMixRGB')
    mix.inputs[1].default_value = colour(.19)
    mix.inputs[2].default_value = colour(1.68)
    link(calc('SUBTRACT', variable, .55), mix.inputs[0])
    base = mix.outputs[0]
    if paint:
        stain = node('ShaderNodeAttribute')
        stain.attribute_name = 'Wear'
        wear = calc('ADD', stain.outputs['Fac'], calc('ADD', grain, calc('MULTIPLY', bands, .75)))
        fade = node('ShaderNodeValToRGB')
        ramp = fade.color_ramp
        ramp.elements[0].position = .42
        ramp.elements[1].position = .49
        link(calc('SUBTRACT', wear, .77), fade.inputs[0])
        chip = node('ShaderNodeMixRGB')
        chip.inputs[2].default_value = (.047, .016, .006, 1.)
        link(fade.outputs[0], chip.inputs[0])
        link(base, chip.inputs[1])
        exposed = node('ShaderNodeMixRGB')
        exposed.inputs[2].default_value = (.26, .126, .061, 1.)
        link(calc('MULTIPLY', calc('SUBTRACT', wear, 1.47), 9.), exposed.inputs[0])
        link(chip.outputs[0], exposed.inputs[1])
        base = exposed.outputs[0]
        link(calc('ADD', calc('MULTIPLY', grain, .42), .13), bs['Roughness'])
    link(base, bs['Base Color'])
    bump = node('ShaderNodeBump')
    bump.inputs['Distance'].default_value = .002 if paint else .004
    bump.inputs['Strength'].default_value = .42
    link(grain, bump.inputs['Height'])
    link(bump.outputs[0], bs['Normal'])
    return mat


class Parts:
    def __init__(self):
        self.by_mat = defaultdict(lambda: ([],[],[]))

    def add(self, mat, vertices, faces, wear=None):
        vs, fs, ws = self.by_mat[mat]
        start = len(vs)
        vs.extend(vertices)
        fs.extend(tuple(start+i for i in f) for f in faces)
        ws.extend(wear if wear is not None else [0.]*len(vertices))

    def box(self, mat, x,y,z, sx,sy,sz):
        v = [(x+i*sx*.5, y+j*sy*.5, z+k*sz*.5) for k in (-1,1)
             for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
        self.add(mat, v, [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])

    def rod(self, mat, a, b, r, n=12):
        axis = (Vector(b)-Vector(a)).normalized()
        u = axis.orthogonal().normalized()*r
        v = axis.cross(u)
        ring = [cos(i*2*pi/n)*u+sin(i*2*pi/n)*v for i in range(n)]
        pts = [Vector(p)+q for p in (a,b) for q in ring]
        self.add(mat, pts, [tuple(reversed(range(n))),tuple(range(n,2*n))]+[
            (i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)])

    def build(self, offset=0.):
        for mat,(v,f,w) in self.by_mat.items():
            mesh = bpy.data.meshes.new(mat.name)
            mesh.from_pydata(v, [], f)
            mesh.materials.append(mat)
            wear = mesh.attributes.new('Wear','FLOAT','POINT')
            wear.data.foreach_set('value', w)
            mesh.update()
            obj = bpy.data.objects.new(mat.name, mesh)
            bpy.context.scene.collection.objects.link(obj)
            obj.location.x = offset
            if mat.name in ('Skin','Steel','Lips','Oxide','Rivets'):
                bevel = obj.modifiers.new('Rolled edges','BEVEL')
                bevel.width, bevel.segments = .0035, 2
                bevel.limit_method = 'ANGLE'
                bevel.angle_limit = .89


# Original stencil masks.
FONT = {
    '0':'6999996', '1':'2622227', '2':'e11e88f', '3':'e11611e',
    '4':'999f111', '5':'f88e11e', '6':'788e996', '7':'f112244',
    '8':'6996996', '9':'699711e', ' ':'0000000',
    'Т':'f666666','А':'699f999','Р':'e99e888','И':'99bd999','С':'7888887',
    'Н':'999f999','К':'99aca99','В':'e99e99e','Л':'7999999','О':'6999996',
    'П':'f999999','Е':'f88e88f','М':'9ff9999','Д':'69999f9',
    'У':'999711e','З':'e11611e','Г':'f888888','Х':'9966699','Б':'f88e99e',
    '-':'000f000', '.':'0000006', ',':'0000064'
}


# Custom painted train numerals. Line centre coordinates on a 3 by 6 grid.
DIGITS = {
    '0': ('10 20 31 35 26 16 05 01 10',),
    '1': ('01 20 26', '06 36'),
    '2': ('01 10 20 31 32 05 06 36',),
    '3': ('00 30 13 23 34 35 26 16 05',),
    '4': ('20 04 34', '21 26'),
    '5': ('30 00 03 13 23 34 35 26 16 05',),
    '6': ('30 10 01 05 16 26 35 34 23 03',),
    '7': ('00 30 16',),
    '8': ('10 20 31 32 23 13 02 01 10', '13 04 05 16 26 35 34 23'),
    '9': ('06 26 35 31 20 10 01 02 13 33',),
}


def serial(parts, ink, s, left, y, top, height):
    scale = height/7.
    for i, digit in enumerate(s):
        # Keep overlapping stroke joins on separate planes, one cap per point.
        ends = set()
        for row, chain in enumerate(DIGITS[digit]):
            pts = [(left+(i*5+int(a))*scale,top-int(b)*scale) for a,b in chain.split()]
            for j, ((x,z),(xx,zz)) in enumerate(zip(pts,pts[1:])):
                u,v = xx-x,zz-z
                k = .439*scale/hypot(u,v)
                dx,dz = -v*k,u*k
                face = y - .00016*(j+row*9)
                parts.add(ink, [(x-dx,face,z-dz),(xx-dx,face,zz-dz),(xx+dx,face,zz+dz),(x+dx,face,z+dz)],
                          [(0,1,2,3)])
            ends.update(pts)
        for x,z in sorted(ends):
            parts.add(ink,[(x+scale*.439*cos(a*pi/7),y-.0034,z+scale*.439*sin(a*pi/7))
                           for a in range(14)], [tuple(range(14))])


def wagon(frame):
    suffix, dx,dz,radius,depth,angle,colour = TAKES[frame]
    rng = Random(int(suffix))
    skin = material('Skin',colour,.49,.42,True,int(suffix))
    lip = material('Lips',tuple(.75*v for v in colour),.58,.35,True,int(suffix))
    hardware = material('Steel',(.061,.067,.065),.78,.41)
    dark = material('Underbody',(.016,.017,.018),.72,.42)
    patina = material('Oxide',(.104,.044,.017),.51,.55)
    rivet = material('Rivets',(.131,.103,.078),.8,.37)
    ink = material('Chalk',(.71,.72,.605),.19,.66)
    amber = material('Marks',(.84,.42,.07),.41,.36)
    p = Parts()
    box, rod = p.box, p.rod

    def text(s,x,y,z,h):
        unit = h/7.
        for i, char in enumerate(s):
            for j, code in enumerate(FONT[char]):
                for k in range(4):
                    if int(code,16) & 8>>k:
                        box(ink,x+unit*(i*5+k),y,z-unit*j,unit*1.015,.0012,unit*1.01)

    def pin(x,y,z,r=.016):
        rod(rivet,(x,y,z),(x,y-.019,z),r,10)
    # Rear shell and overhanging arched roof.
    box(dark,0.,.24,2.72,13.86,2.93,3.08)
    for i in range(29):
        y = -1.53+i*.109
        z = 4.65-.158*y*y
        box(hardware,0.,y,z,13.95,.115,.075)
    box(hardware,0.,-1.545,4.29,13.98,.122,.099)
    for side in (-1,1):
        box(skin,side*4.335,-1.484,2.79,5.13,.085,2.992)
    # Horizontal pressure ribs and rolled uprights. Leave a flat ID panel.
    for side in (-1,1):
        for i in range(4):
            x = side*(2.485+i*1.24)
            if side==1 or i!=0:
                for j in range(12):
                    box(skin,x,-1.541,1.425+.229*j,1.11,.051,.096)
            else:
                for j in range(4):
                    box(skin,x,-1.541,1.425+.229*j,1.11,.051,.096)
            t = side*(1.865+i*1.24)
            box(lip,t,-1.557,2.766,.157,.069,2.966)
            box(skin,t,-1.618,2.755,.088,.091,2.994)
            for j in range(13):
                pin(t,-1.662,1.384+j*.223)
        box(skin,side*4.46,-1.59,1.254,5.04,.121,.152)
    # Rolling stock control digit. Choose the fourth serial digit
    # so the eight painted digits satisfy the usual alternating sum.
    values = [int(k) * (1 if i%2 else 2) for i,k in enumerate('2470'+suffix)]
    top = '247'+str(-sum(n//10+n%10 for n in values)%10)
    serial(p,ink,top,-2.921,-1.529,3.97,.215)
    serial(p,ink,suffix,-2.997,-1.53,3.615,.365)
    text('68 Т',-2.923,-1.531,3.077,.142)
    text('ТАРА 24.5',-2.932,-1.531,2.82,.123)
    text('Р 57-16',-2.929,-1.531,2.576,.095)

    box(dark,2.55,-1.584,1.845,.891,.038,.453)
    text('ИНВ. 26',2.211,-1.606,1.964,.082)
    text('Т-16',2.188,-1.606,1.807,.083)
    for side in (-1,1):
        for z in (1.68,2.01):
            pin(2.55+side*.403,-1.607,z,.01)
        box(amber,side*3.103,-1.666,2.44,.056,.016,.222)
    for j in range(22):
        x, z = rng.uniform(-4.91,4.91),rng.uniform(1.31,4.16)
        if abs(x)<2.02 or -3.1<x<-1.86:
            continue
        for k in range(5):
            y = -1.570
            a = x+rng.uniform(-.082,.082)
            h = z+rng.uniform(-.015,.015)
            rod(patina,(a,y,h),(a+.19,y,h+.033),.0045,6)

    # Dense pressed sheet. Its damaged ridges and torn paint share one field.
    nx,nz = 228,216
    vertices, wear = [], []
    for j in range(nz+1):
        z = 1.32 + j*2.901/nz
        for i in range(nx+1):
            x = -1.73 + i*3.46/nx
            u = cos(angle)*(x-dx)+sin(angle)*(z-dz)
            v = cos(angle)*(z-dz)-sin(angle)*(x-dx)
            v += .055*sin(u*6.)+.018*sin(14*u)
            k = (u/radius)**2+(v/(radius*.59))**2
            fold = exp(-abs(v)*22.-(u/radius)**2*1.7)
            impact = depth*(.84*exp(-k*2.65)-.27*exp(-((sqrt(k)-.82)*5.)**2)+.43*fold)
            rib = max(0., min(1., .49+1.21*cos(2*pi*(z-1.386)/.235)))
            lip_end = min(1.,(1.73-abs(x))*13.)
            y = -1.63-.052*rib*lip_end+impact
            vertices.append((x,y,z))
            wear.append(.76*fold+.47*exp(-((sqrt(k)-.82)*11.)**2)+.17*exp(-(z-1.32)*6.))
    centre = min(vertices,key=lambda p:(p[0]-dx)**2+(p[2]-dz)**2)
    p.add(skin, vertices, [(a,a+1,a+2+nx,a+1+nx) for j in range(nz)
                           for a in range(j*(nx+1),j*(nx+1)+nx)],wear)
    for sign in (-1,1):
        box(lip,sign*1.787,-1.669,2.771,.12,.152,3.058)
        box(hardware,sign*1.728,-1.716,2.772,.032,.054,2.988)
        for j in range(17):
            pin(sign*1.782,-1.749,1.364+j*.175)
    for z in (1.302,4.247):
        box(lip,0,-1.663,z,3.72,.185,.101)
        box(rivet,0,-1.755,z+.029,3.69,.024,.014)
    box(dark,1.62,-1.621,4.32,7.39,.16,.047)
    for x in (-1.55,1.55):
        box(hardware,x,-1.716,4.144,.166,.08,.323)
        rod(rivet,(x,-1.7,4.275),(x,-1.801,4.275),.091,32)
        pin(x,-1.803,4.275,.039)
        for z in (4.021,4.142):
            pin(x,-1.763,z)
    # Steel latch, padlock and grab handles.
    for z in (1.61,2.25,2.85):
        box(hardware,-1.826,-1.739,z,.308,.097,.112)
        rod(patina,(-1.87,-1.798,z-.083),(-1.87,-1.798,z+.083),.047)
        pin(-1.728,-1.799,z)
    rod(rivet,(-1.868,-1.805,1.48),(-1.868,-1.805,3.12),.019)
    rod(rivet,(-1.853,-1.826,2.258),(-1.268,-1.825,2.083),.024)
    box(patina,-1.337,-1.842,2.034,.101,.053,.145)
    for x in (-1.49,1.56):
        rod(hardware,(x,-1.821,2.54),(x,-1.821,3.011),.018)
        for z in (2.54,3.011):
            rod(rivet,(x,-1.687,z),(x,-1.821,z),.02)
    # Sills and undercarriage.
    for y in (-1.462,1.462):
        box(hardware,0.,y,1.075,13.84,.12,.244)
        for z in (.941,1.201):
            box(dark,0.,y,z,13.94,.21,.038)
    for x in range(-6,7):
        box(dark,x,0.,1.039,.153,2.94,.217)
        for d in (-.267,.267):
            pin(x+d,-1.534,1.058,.019)
        if x%2:
            box(amber,x,-1.537,1.08,.284,.026,.048)
    for side in (-1,1):
        b=4.84*side
        for x in (b-.89,b+.89):
            for y in (-.792,.792):
                rod(dark,(x,y-.083,.644),(x,y+.083,.644),.457,56)
                rod(hardware,(x,y-.086,.644),(x,y+.086,.644),.363,56)
                rod(dark,(x,y-.091,.644),(x,y+.091,.644),.299,56)
            rod(rivet,(x,-1.23,.644),(x,1.23,.644),.11,24)
            box(dark,x,-1.071,.665,.435,.33,.344)
            rod(hardware,(x,-1.19,.644),(x,-1.303,.644),.147,32)
            for a in range(6):
                pin(x+.102*cos(a*pi/3),-1.304,.644+.102*sin(a*pi/3),.021)
            rod(hardware,(x,-1.07,.643),(b,-1.07,.443),.074,12)
        box(hardware,b,-1.076,.847,2.34,.28,.173)
        box(hardware,b,-1.076,.407,.74,.275,.141)
        for x in (b-.224,b,b+.224):
            for t in range(42):
                def coil(q):
                    return (x+.084*cos(q*.785),-1.096+.084*sin(q*.785),.442+q*.0084)
                rod(rivet,coil(t),coil(t+1),.017,7)
    rod(hardware,(-1.55,-.784,.71),(.05,-.784,.71),.248,44)
    for x in (-1.444,-.212):
        rod(dark,(x,-.784,.71),(x+.065,-.784,.71),.269,44)
    for y in (-1.216,-.812):
        rod(rivet,(-6.93,y,.813),(6.93,y,.813),.025)
    for x in (-.857,.857):
        rod(hardware,(x,-1.513,.968),(x,-1.645,.584),.022)
    box(rivet,0.,-1.645,.584,1.773,.158,.047)
    # Air and brake lines on the far side, visible under the floor.
    for z in (.65,.76,.81):
        rod(hardware,(-6.7,1.01,z),(6.7,1.01,z),.027)
    for x in (1.772,1.995,2.645):
        box(dark,x,-.777,.695,.285,.642,.392)
        box(hardware,x,-1.11,.695,.237,.028,.341)
        pin(x,-1.127,.649)
    p.build(SHIFTS[frame])
    return centre


def track():
    p = Parts()
    steel = material('Rail',(.132,.137,.141),.79,.22)
    gravel = material('Granite',(.085,.088,.099),.05,.39)
    wood = material('Tie',(.055,.037,.023),.04,.39)
    ground = material('Wet',(.027,.028,.033),.29,.19)
    p.box(ground,0.,-2.,-.145,42.,84.,.15)
    trees = material('Woodline',(.012,.021,.029),.02,.91)
    for i in range(98):
        x = -12.+i*.38
        p.box(trees,x,8.,.6,.65,1.,2.18+.42*sin(x*6.1))
    for x in (-2.,4.,9.):
        p.rod(steel,(x,6.,0.),(x,6.,9.5),.125)
        p.box(steel,x,6.,6.26,.16,2.6,.15)
    for y in (4.83,5.24):
        for i in range(-30,30):
            def wire(t):
                return (t*.53,y,6.28-.144*cos(t*.55))
            p.rod(steel,wire(i),wire(i+1),.016)
    p.rod(steel,(6.,4.,.17),(6.,4.,5.92),.073)
    p.rod(steel,(6.,4.,5.92),(5.59,3.42,6.19),.049)
    lamp = material('Sodium',(1.,.55,.14))
    bulb = lamp.node_tree.nodes['Principled BSDF'].inputs
    bulb['Emission Color'].default_value = (1.,.32,.055,1.)
    bulb['Emission Strength'].default_value = 33.
    p.box(lamp,5.57,3.42,6.16,.38,.35,.113)
    p.box(steel,5.57,3.42,6.27,.425,.42,.126)

    for side in (-1,1):
        for width,h,z in ((.145,.016,.022),(.029,.132,.094),(.076,.044,.162)):
            p.box(steel,0.,.784*side,z,31.,width,h)
    for i in range(-14,15):
        x = i*.55
        p.box(wood,x,0.,-.047,.227,2.94,.126)
        for y in (-.784,.784):
            p.box(steel,x,y,.018,.183,.232,.03)
            for j in (-1,1):
                p.rod(steel,(x,y+.082*j,.022),(x,y+.082*j,.076),.018,8)
    rng = Random(741)
    faces = [(i,(i+1)%6,6) for i in range(6)]+[((i+1)%6,i,7) for i in range(6)]
    for _ in range(5800):
        x = rng.uniform(-7.,7.)
        y = rng.uniform(-3.28,1.28)
        z = rng.uniform(-.07,-.041)
        r = rng.uniform(.013,.085)
        if abs(x/.55-round(x/.55))<.234 and y>-1.49:
            continue
        pts = [(x+cos(a*pi/3)*rng.uniform(.5,1.15)*r,y+sin(a*pi/3)*r,z+r*rng.uniform(-.2,.25))
               for a in range(6)]
        pts.extend([(x+r*.12,y-r*.19,z+r*.7),(x,y,z-r*.65)])
        p.add(gravel,pts,faces)
    for x in (-5.69,-1.16):
        p.rod(steel,(x,-9.,-1.),(x,-9.,1.),.024)
    p.rod(steel,(-7.,-9.,.79),(4.,-9.,.79),.013)
    for i in range(52):
        x = -6.+i*.104
        for sign in (1,-1):
            p.rod(steel,(x,-9.,.81),(x+sign*.36,-9.,.19),.0021,5)
    p.build()


def camera(samples, percent):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = samples
    scene.cycles.seed = 35
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.resolution_percentage = percent
    scene.render.resolution_x, scene.render.resolution_y = 960,540
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.image_settings.quality = 95
    scene.display_settings.display_device = 'sRGB'
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('North')
    scene.world.color = (.018,.047,.118)
    scene.view_settings.exposure = -.65

    def aim(data, loc, target):
        obj = bpy.data.objects.new(data.name,data)
        scene.collection.objects.link(obj)
        obj.location = loc
        obj.rotation_euler = (Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
        return obj

    cam = aim(bpy.data.cameras.new('Crossing'), (-4.2,-13.3,1.48),(-.73,-1.56,2.136))
    cam.data.lens = 46.
    cam.data.dof.use_dof = True
    cam.data.dof.focus_distance = 12.3
    cam.data.dof.aperture_fstop = 2.
    scene.camera = cam
    for xyz, at, power, colour, scale in (
            ((-3.4,-4.25,6.7),(-1.9,-1.54,2.21),1680,(1.,.48,.18),1.55),
            ((4.47,-2.96,4.89),(1.3,-1.6,2.17),1480,(.26,.56,1.),1.72),
            ((-1.5,-7.,2.2),(0.,-1.52,2.),172,(.56,.73,1.),4.),
            ((-1.1,2.5,6.),(0.,0.,0.),2230,(.21,.53,1.),1.45),
            ((-3.2,-3.1,.64),(-1.,-1.,.54),28,(.48,.59,1.),2.)):
        data = bpy.data.lights.new('Yard','AREA')
        data.energy,data.color,data.size = power,colour,scale
        aim(data, xyz, at)
    return scene


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    cli.add_argument('--frames', type=int, nargs='+', default=range(8), choices=range(8))
    cli.add_argument('--samples', type=int, default=10)
    cli.add_argument('--percent', type=int, default=100)
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.samples<1 or not 1<=args.percent<=100:
        cli.error('Positive sample count and percentage within 1..100 required')
    if TAKES[2]!=TAKES[6] or len({data[0] for data in TAKES})!=7 or SHIFTS[6]-SHIFTS[2]!=.5:
        raise ValueError('The projector needs exactly one pair 50 cm apart')
    args.out.mkdir(exist_ok=True,parents=True)
    for index in args.frames:
        scene = camera(args.samples,args.percent)
        track()
        centre = wagon(index)
        bpy.context.view_layer.update()

        def pixel(x,y,z):
            pt = world_to_camera_view(scene,scene.camera,Vector((x+SHIFTS[index],y,z)))
            return tuple(round(c,2) for c in (pt.x*960,(1.-pt.y)*540))
        # The bevel modifier may move the ray hit off the original vertex.
        # A second sheet or foreground object must not hide the impact.
        target = Vector(centre)+Vector((SHIFTS[index],0,0))
        cam = scene.camera.location
        hit, loc, *_ = scene.ray_cast(bpy.context.evaluated_depsgraph_get(),cam,(target-cam).normalized())
        if not hit or (loc-target).length>.018:
            raise ValueError(f'Check dent visibility on frame {index}')
        print('projection (960x540, top-left)', index, pixel(*centre), 'ray residual mm', round((loc-target).length*1000.,2),
              'door',pixel(-1.85,-1.72,4.28),pixel(1.85,-1.72,1.28),flush=True)
        scene.render.filepath = str((args.out/f'frame{index}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    main()
