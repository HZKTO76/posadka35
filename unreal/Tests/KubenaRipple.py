"""Сравнение материала на SM_kubena_73 при фиксированной регистрации воды.
Камеры High и Bank используют итоговый кадр загрузки из KubenaBoard.py.
Шум, отражения и прозрачность — Blender Cycles. Время материала 0 с.
Геометрия проекта. © участники OpenStreetMap, ODbL 1.0.
"""
import hashlib
import json
import math
from pathlib import Path


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def material(mat,folder,rain):
    """Reconstruct the dry material at time zero, world and light unchanged."""
    import bpy
    tree=mat.node_tree
    add=tree.nodes.new
    link=tree.links.new
    bs=tree.nodes.get('Principled BSDF')
    def wire(pin,x):
        if isinstance(x,(int,float,tuple)):pin.default_value=x
        else:link(x,pin)
    def calc(op,a,b=None):
        n=add('ShaderNodeMath')
        n.operation=op
        wire(n.inputs[0],a)
        if b is not None:wire(n.inputs[1],b)
        return n.outputs[0]
    def mul(a,b):return calc('MULTIPLY',a,b)
    def plus(a,b):return calc('ADD',a,b)
    def sub(a,b):return calc('SUBTRACT',a,b)
    def vec(x,y,z=0.):
        n=add('ShaderNodeCombineXYZ')
        for pin,k in zip(n.inputs,(x,y,z)):wire(pin,k)
        return n.outputs[0]
    def split(x):
        n=add('ShaderNodeSeparateXYZ')
        link(x,n.inputs[0])
        return n.outputs[:3]
    def texture(name,size):
        t=bpy.data.images.load(str((folder/name).resolve()),check_existing=True)
        if tuple(t.size)!=size:raise ValueError('unexpected '+name+' resolution')
        t.colorspace_settings.name='Non-Color'
        t.alpha_mode='CHANNEL_PACKED'
        return t
    def fetch(t,uv,repeat):
        n=add('ShaderNodeTexImage')
        n.image=t
        n.interpolation='Linear'
        n.extension='REPEAT' if repeat else 'EXTEND'
        link(uv,n.inputs['Vector'])
        return split(n.outputs[0])
    flow=texture('KubenaFlow.png',(1024,1024))
    depth=texture('KubenaDepth.png',(2048,1024))
    uv=add('ShaderNodeUVMap')
    uv.uv_map='UV0'
    raw=uv.outputs[0]
    u,v,_=split(raw)
    x,y=mul(u,1700.),mul(sub(1.,v),1100.)
    # Blender V is inverted relative to UV0. Invert after each UE lookup transform.
    ax,ay,ab=fetch(flow,vec(mul(x,1./12.),sub(1.,mul(y,1./12.))),True)
    bx,by,bb=fetch(flow,vec(mul(y,-1./3.7),sub(1.,mul(x,1./3.7))),True)
    r,g,_=fetch(depth,raw,False)
    if rain:
        rx,ry,rb=fetch(flow,vec(mul(x,1./.94),sub(1.,mul(y,1./.94))),True)
    weight=mul(.50,plus(.48,mul(.52,g)))
    nx=mul(weight,plus(sub(ax,.5),mul(.41,sub(by,.5))))
    ny=mul(weight,sub(sub(ay,.5),mul(.41,sub(bx,.5))))
    if rain:
        nx=plus(nx,mul(weight,mul(.95,sub(rx,.5))))
        ny=plus(ny,mul(weight,mul(.95,sub(ry,.5))))
    nz=calc('SQRT',calc('MAXIMUM',0.,sub(1.,plus(mul(nx,nx),mul(ny,ny)))))
    n=add('ShaderNodeNormalMap')
    n.uv_map='UV0'
    n.space='TANGENT'
    n.inputs['Strength'].default_value=1.
    link(vec(plus(.5,mul(.5,nx)),sub(.5,mul(.5,ny)),plus(.5,mul(.5,nz))),n.inputs['Color'])
    link(n.outputs['Normal'],bs.inputs['Normal'])
    hue=add('ShaderNodeMixRGB')
    hue.blend_type='MIX'
    link(r,hue.inputs[0])
    hue.inputs[1].default_value=(.084,.069,.038,1.)
    hue.inputs[2].default_value=(.016,.038,.039,1.)
    color=add('ShaderNodeVectorMath')
    color.operation='SCALE'
    link(hue.outputs[0],color.inputs[0])
    link(plus(.87,mul(.26,ab)),color.inputs['Scale'])
    link(color.outputs[0],bs.inputs['Base Color'])
    rough=plus(.083,mul(.032,plus(bb,sub(1.,g))))
    if rain:rough=plus(rough,plus(.082,mul(.045,rb)))
    link(rough,bs.inputs['Roughness'])
    link(plus(.49,mul(.455,r)),bs.inputs['Alpha'])
    bs.inputs['Metallic'].default_value=0.
    # F0 = ((1.333-1)/(1.333+1))² ≈ 0.02037, UE specular * .08 ≈ 0.0204.
    bs.inputs['IOR'].default_value=1.333
    bs.inputs['Specular IOR Level'].default_value=.5


def render(args,spec,scene,obj,mats,sources,geometry):
    import bpy
    from mathutils import Vector
    out=args.ripple
    out.mkdir(parents=True,exist_ok=True)
    prior=json.loads((args.out/'Blender.json').read_bytes())
    if ('water' not in spec or prior['added_triangles']!=274 or prior['assets']!=sources or
        prior['geometry']!=geometry or prior['seed']!=scene.cycles.seed or prior['ev']!=args.ev or
        prior['meadow_sha256']!=digest(args.out/'Flora.json') or
        prior['tree_cells_sha256']!=digest(Path(spec['cells']))):
        raise ValueError('only Kubena material may change')
    def pose():
        return [list(obj.location),list(obj.rotation_euler),obj.data.lens,obj.data.sensor_width,scene.cycles.seed]
    if pose()!=prior['poses']['After']:raise ValueError('source pose')
    if args.macro:args.shore=True
    if args.rain and (args.shore or args.out.name!='Bank'):raise ValueError('use Bank rain only')
    name='Rain' if args.rain else 'Macro' if args.macro else 'Shore' if args.shore else args.out.name
    eye=spec['eye']
    if args.shore:
        # Surface sampled on the actual city_45 MI78 at X=-1577.3 Y=226.
        # Keep the Bank scene, including its LOD selection and shadow margin.
        eye=[-1577.3,226.,-1.57793741+1.2]
        delta=[v-w for v,w in zip(eye,spec['eye'])]
        obj.location=Vector((-delta[0],delta[1],delta[2]))
        obj.rotation_euler=Vector((-.70,.714,math.tan(math.radians(-13.)))).to_track_quat('-Z','Y').to_euler()
    if args.macro:
        obj.rotation_euler=Vector((-.70,.714,math.tan(math.radians(-35.)))).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=38.
    saved=pose()
    def render_file(path):
        scene.render.filepath=str(path.resolve())
        bpy.ops.render.render(write_still=True)
        if pose()!=saved:raise ValueError('camera drift')
    if args.shore:
        original=out/(name+'Before.png')
        render_file(original)
    else:
        original=args.out/'After.png'
        if prior['width']!=args.width or prior['samples']!=args.samples:
            raise ValueError('image quality changed')
    if args.rain:
        original=out/'Bank.png'
        bank=json.loads((out/'Bank.json').read_bytes())
        if bank['pose']!=saved or bank['inputs'][str(original)]!=digest(original):
            raise ValueError('rain comparison must use identical dry Bank pose')
    material(mats[167],args.ripple_textures,args.rain)
    revised=out/(name+'.png')
    render_file(revised)
    inputs=[args.ripple_textures/p for p in ('KubenaFlow.png','KubenaDepth.png')]
    report=dict(source='Blender Cycles '+bpy.app.version_string+' on unchanged P35M. Diagnostic river response, 0 s.',rain=int(args.rain),
                eye=eye,pose=saved,prior=str(args.out/'Blender.json'),prior_sha256=digest(args.out/'Blender.json'),
                before=str(original),after=str(revised),inputs={str(p):digest(p) for p in [*inputs,original,revised]},
                geometry=geometry,water_sha256=digest(Path(spec['water'][0])),width=args.width,samples=args.samples)
    (out/(name+'.json')).write_text(json.dumps(report,indent=2),encoding='utf8')
