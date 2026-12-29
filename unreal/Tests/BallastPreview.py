"""Cycles approximation of M_Ballast. Input PNGs are uncompressed, with DirectX normals.
The preview keeps the measured vertex tint, UV0 scale and two independently rotated samples.
"""
import hashlib
from pathlib import Path

ROOT=Path('Content/Python/Ballast')


def shader(metadata,wetness=0.):
    import bpy
    mat=bpy.data.materials.new('MI_Ballast')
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
        path=ROOT/('Ballast'+key+'.png')
        metadata[key]=hashlib.sha256(path.read_bytes()).hexdigest()
        n=create('ShaderNodeTexImage')
        n.image=bpy.data.images.load(str(path),check_existing=True)
        n.image.alpha_mode='CHANNEL_PACKED'
        if key!='Base':n.image.colorspace_settings.name='Non-Color'
        link(coords,n.inputs['Vector'])
        return n
    u,w,_=channels(create('ShaderNodeTexCoord').outputs['UV'])
    v=sub(1,w)
    x=mul(u,1/.31)
    y=mul(v,1/.31)
    a=xyz(x,sub(1,y))
    b=xyz(sub(.38,mul(y,.843)),sub(.83,mul(x,.843)))
    first=image('Base',a)
    second=image('Base',b)
    patch_a=math('SINE',add(mul(.73,x),mul(1.31,y)))
    patch_b=math('SINE',add(add(mul(-1.63,x),mul(.89,y)),mul(.72,patch_a)))
    f=smooth(-.47,.47,add(patch_a,mul(.82,patch_b)))
    rough=mix(first.outputs[1],second.outputs[1],f)
    wet=sat(mul(wetness,add(add(.84,mul(.055,patch_b)),mul(.24,sub(rough,.8)))))
    intensity=mul(add(1,mul(.066,patch_b)),sub(1,mul(.41,wet)))
    attr=create('ShaderNodeVertexColor');attr.layer_name='Source'
    rgb=[]
    for c,d,t,g in zip(channels(first.outputs[0]),channels(second.outputs[0]),
                       channels(attr.outputs[0]),(171,173,178)):
        rgb.append(sat(mul(mul(mix(c,d,f),mul(t,255./g)),intensity)))
    link(xyz(*rgb),bs.inputs['Base Color'])
    link(math('MINIMUM',.98,math('MAXIMUM',.17,mix(rough,add(.12,mul(.32,rough)),wet))),
         bs.inputs['Roughness'])
    def slope(coord):
        return [sub(mul(2,c),1) for c in channels(image('Normal',coord).outputs[0])[:2]]
    nx,ny=slope(a)
    mx,my=slope(b)
    gain=sub(1,mul(.27,wet))
    dx=mul(mix(nx,my,f),gain)
    dy=mul(mix(ny,mul(-1,mx),f),gain)
    dz=math('SQRT',math('MAXIMUM',.012,sub(1,add(mul(dx,dx),mul(dy,dy)))))
    norm=math('SQRT',add(add(mul(dx,dx),mul(dy,dy)),mul(dz,dz)))
    scale=math('DIVIDE',.5,norm)
    normal=create('ShaderNodeNormalMap')
    link(xyz(add(.5,mul(dx,scale)),sub(.5,mul(dy,scale)),add(.5,mul(dz,scale))),normal.inputs['Color'])
    link(normal.outputs[0],bs.inputs['Normal'])
    return mat
