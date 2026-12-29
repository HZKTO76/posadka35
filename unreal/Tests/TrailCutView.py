"""Same-camera micrograph of the MT incision, outside UE.

Run with bpy 4.3: python3 -B Tests/TrailCutView.py render <out>
Then with Pillow: python3 -B Tests/TrailCutView.py sheet <out>
"""
import argparse
from pathlib import Path

import numpy as np

STATES = ('before', 'after')
WIDTH = .040  # mm
SIZE = 600, 320


def unit(p):
    return p/np.linalg.norm(p)


def data(out):
    pair = []
    for name in STATES:
        with np.load(out/(name+'.npz')) as src:
            pair.append(dict(src))
    old, new = pair
    turned, = np.flatnonzero(old['turned'])
    if new['turned'].any() or not np.array_equal(old['faces'],new['faces']):
        raise ValueError('expected matched topology and one corrected face')
    # Look obliquely across the fold. Align the longest edge on screen
    # and retain the same physical centre and basis before and after.
    normal = unit(np.array([-.9431304392381,0.,-.2937747739611]))
    a,b,c = old['xyz'][old['faces'][turned]]
    right = unit(b-c-normal*((b-c)@normal))
    tilt = np.deg2rad(12.)
    normal = normal*np.cos(tilt)+np.cross(normal,right)*np.sin(tilt)
    roll = np.deg2rad(17.)
    right = right*np.cos(roll)-np.cross(normal,right)*np.sin(roll)
    basis = np.array([right,np.cross(normal,right),normal])
    mid = .5*(old['xyz']+new['xyz'])
    centre = np.array([.48,.04,.48])@mid[old['faces'][turned]]
    for item in pair:
        xyz = (item['xyz']-centre)@basis.T
        if not np.isfinite(xyz).all():
            raise ValueError('invalid positions')
        item['local'] = xyz
        item['face'] = turned
        a,b,c = item['xyz'][item['faces'][turned]]
        n = np.cross(b-a,c-a)
        if 'ref' in item:
            cosine = np.clip(unit(n)@unit(item['ref'][turned]),-1.,1.)
            item['metric'] = f'Поворот нормали   {np.degrees(np.arccos(cosine)):.2f}°'.replace('.',',')
        else:
            item['metric'] = f'Площадь грани   {np.linalg.norm(n)*5.e5:.2f} мкм²'.replace('.',',')
    return pair


def render(out, frames=None):
    import bpy
    from mathutils import Vector

    def material(label, rgb):
        mat = bpy.data.materials.new(label)
        mat.use_nodes = True
        node = mat.node_tree.nodes.get('Principled BSDF')
        node.inputs['Base Color'].default_value = (*rgb,1.)
        node.inputs['Roughness'].default_value = .65
        return mat

    for i, (state, frame) in enumerate(zip(STATES,frames if frames is not None else data(out))):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        s = bpy.context.scene
        s.render.engine = 'CYCLES'
        s.cycles.samples, s.cycles.max_bounces = 12, 1
        s.cycles.use_denoising = False
        s.render.resolution_x,s.render.resolution_y = SIZE
        s.render.resolution_percentage = 100
        s.world = bpy.data.worlds.new('Studio')
        s.world.color = (.085,.115,.15)
        # Isolate the faces sharing a corner with the measured triangle.
        # 1 unit = 100 micrometres, common rigid transform for both crops.
        faces, index = frame['faces'],frame['face']
        ids = np.flatnonzero(np.isin(faces,faces[index]).any(axis=1))
        mesh = bpy.data.meshes.new('Niva MT')
        mesh.from_pydata((10.*frame['local']).tolist(),[],faces[ids].tolist())
        mesh.update()
        for j, tone in enumerate((.07,.15,.26)):
            mesh.materials.append(material(str(j),(tone*.68,tone*.83,tone)))
        mesh.materials.append(material('Measured',(.04,.74,.52) if i else (.94,.19,.045)))
        for face, k in zip(mesh.polygons,ids):
            face.material_index = 3 if k==index else int(k%3)
        s.collection.objects.link(bpy.data.objects.new('Shoulder',mesh))
        cam = bpy.data.cameras.new('Inspection')
        s.camera = bpy.data.objects.new('Inspection',cam)
        s.collection.objects.link(s.camera)
        s.camera.location = (0.,0.,4.)
        cam.type,cam.ortho_scale = 'ORTHO',10.*WIDTH
        cam.clip_start = .001
        for pos, power, colour in [((-.5,.7,1.8),76.,(1.,.93,.83)),((.2,-.8,1.),22.,(.6,.81,1.))]:
            area = bpy.data.lights.new('Softbox','AREA')
            area.energy,area.size,area.color = power,1.1,colour
            obj = bpy.data.objects.new('Softbox',area)
            s.collection.objects.link(obj)
            obj.location = pos
            obj.rotation_euler = (-Vector(pos)).to_track_quat('-Z','Y').to_euler()
        s.render.image_settings.file_format = 'JPEG'
        s.render.image_settings.quality = 93
        s.render.filepath = str((out/(state+'.jpg')).resolve())
        bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    panel = Image.new('RGB',(1256,566),'#101820')
    d = ImageDraw.Draw(panel)
    def text(x,y,msg,size,ink='#eef5fa',bold=False):
        f = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        d.text((x,y),msg,fill=ink,font=f,anchor='lm')
    text(20,35,'Нива MT    /    Кромка разрыва левой передней шины',30,bold=True)
    text(20,78,'Шаг 160    ·    Показаны грань 10356 и её соседи    ·    Одна камера    ·    Ширина кадра 40 мкм',21,'#b8c9d6')
    for i,(name,item) in enumerate(zip(STATES,data(out))):
        x = 20+616*i
        ink = '#7ff1c7' if i else '#ffa27a'
        text(x,122,'После' if i else 'До',23,ink,True)
        text(x+150,122,item['metric'],21)
        with Image.open(out/(name+'.jpg')) as photo:
            if photo.size!=SIZE:
                raise ValueError('unexpected image size')
            panel.paste(photo,(x,150))
        d.rectangle((x+14,423,x+174,459),fill='#101820')
        d.line((x+24,441,x+99,441),fill='white',width=4)
        text(x+108,441,'5 мкм',17)
    text(20,505,'Цветом выделена одна и та же грань. Оттенки соседних граней условные.',20)
    text(20,541,'Blender 4.3 Cycles    /    P35M после смещения вершин    /    Вне UE',20,'#9edacd')
    panel.save(out/'TrailCut.jpg',quality=93,subsampling=0)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('render','sheet'))
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    (render if args.mode=='render' else sheet)(args.out)
