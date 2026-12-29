"""Blender approximation of the platform material for StationPreview --platform.
Traces P35M geometry and original PNGs. Cycles filters the paint by ray sampling,
without UE normal compression, shader derivatives, reflections or runtime weather.
"""
import hashlib
from pathlib import Path

ROOT=Path('Content/Python/Platform')


def shader(metadata,wetness=0.):
    import bpy
    mat=bpy.data.materials.new('MI_Platform')
    mat.use_nodes=True
    tree=mat.node_tree
    create=tree.nodes.new
    bs=tree.nodes.get('Principled BSDF')
    def link(x,dst):
        if isinstance(x,(int,float)):dst.default_value=x
        else:tree.links.new(x,dst)
    def math(op,*args):
        n=create('ShaderNodeMath');n.operation=op
        for a,b in zip(args,n.inputs):link(a,b)
        return n.outputs[0]
    def add(a,b):return math('ADD',a,b)
    def sub(a,b):return math('SUBTRACT',a,b)
    def mul(a,b):return math('MULTIPLY',a,b)
    def sat(x):return math('MINIMUM',1,math('MAXIMUM',0,x))
    def smooth(a,b,x):
        t=sat(mul(sub(x,a),1./(b-a)))
        return mul(mul(t,t),sub(3,mul(2,t)))
    def mix(a,b,f):return add(a,mul(sub(b,a),f))
    def xyz(x,y,z=0):
        n=create('ShaderNodeCombineXYZ')
        for a,b in zip((x,y,z),n.inputs):link(a,b)
        return n.outputs[0]
    def channels(v):
        n=create('ShaderNodeSeparateXYZ')
        link(v,n.inputs[0])
        return tuple(n.outputs)
    def image(key,coords):
        path=ROOT/('Platform'+key+'.png')
        metadata[key]=hashlib.sha256(path.read_bytes()).hexdigest()
        n=create('ShaderNodeTexImage')
        n.image=bpy.data.images.load(str(path),check_existing=True)
        n.image.alpha_mode='CHANNEL_PACKED'
        if key!='Base':n.image.colorspace_settings.name='Non-Color'
        link(coords,n.inputs['Vector'])
        return n
    u,w,_=channels(create('ShaderNodeTexCoord').outputs['UV'])
    v=sub(1,w)
    coord=xyz(mul(u,1/1.5),sub(1,mul(v,1/1.5)))
    base=image('Base',coord)
    nx,ny,nz=channels(image('Normal',coord).outputs[0])
    attr=create('ShaderNodeVertexColor');attr.layer_name='Source'
    tone,top,paved=channels(attr.outputs[0])
    vy=mix(mul(-1/.55,v),mul(v,mix(.56,.20,paved)),top)
    def runs(x,y):
        clamp=math('MAXIMUM',.002,math('MINIMUM',.998,y))
        return channels(image('Runs',xyz(x,sub(1,clamp))).outputs[0])
    r,g,b=runs(mul(u,1/12.),vy)
    h,j,k=runs(sub(.39,mul(u,1/19.7)),add(mul(vy,.89),.07))
    trails=sat(sub(add(mul(.79,r),mul(.38,h)),.07))
    damp=mix(b,k,.34)
    loss=mix(g,j,.20)
    edge=add(math('ABSOLUTE',sub(v,.30)),mul(sub(loss,.30),.029))
    line=sub(1,smooth(.058,.062,edge))
    grain=channels(base.outputs[0])
    wear=smooth(.25,.81,add(loss,mul(sub(.31,grain[1]),1.1)))
    paint=mul(mul(top,sub(1,paved)),mul(line,sub(1,mul(.93,wear))))
    grime=mul(trails,mix(.68,.16,top))
    wet=mul(wetness,mul(add(.47,mul(.53,damp)),mix(.61,1.,top)))
    def shade(q,a,b,c):
        concrete=mul(mul(q,mix(a,b,grime)),sub(1,grime))
        dry=mix(mix(concrete,mul(q,c),paved),add(.49,mul(.37,q)),paint)
        return mul(mul(dry,tone),sub(1,mul(.36,wet)))
    rgb=xyz(*(shade(*a) for a in zip(grain,(.94,.98,1.),(.89,.80,.69),(.235,.251,.273))))
    link(rgb,bs.inputs['Base Color'])
    rough=sat(add(base.outputs[1],sub(mul(.045,paved),mul(.13,paint))))
    link(mix(rough,add(.13,mul(.15,rough)),wet),bs.inputs['Roughness'])
    normal=create('ShaderNodeNormalMap')
    link(xyz(nx,sub(1,ny),nz),normal.inputs['Color'])
    link(mul(add(1,mul(.34,sub(paved,paint))),sub(1,mul(.44,wet))),normal.inputs['Strength'])
    link(normal.outputs[0],bs.inputs['Normal'])
    return mat
