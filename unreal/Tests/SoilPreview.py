"""MI78 comparison on exported P35M terrain in Blender Cycles.
From unreal/ after exporting the inputs for CanopyPreview.py --edge:
d=Saved/Forest/SoilViews
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -1602.4032 -1235.6768 -1602.73 -1235.97 -1560 -1263.5 -1587 -1206 "$d/Flora.json"
for stage in Before After; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/Spruce/Edge.txt --porches Saved/North/Porches/After --spruce-meshes Saved/SpruceCollar/Near --soil "$stage" --meadow "$d/Flora.json" --width 720 --samples 32 --instances 90 --ev .45 --out "$d/$stage"
done
python3 -B Tests/SoilPreview.py "$d"
Rebuild SURFACE_NOISE using the exact unsigned hash at integer lattice corners.
World coordinates and tile masks come from the live meshes. Approximate footprint
filtering, PNG samples, no UE, BC compression, wind, or temporal reconstruction.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from hashlib import sha256
from pathlib import Path
import json
import numpy as np

SCALES=(16.,3.75,.71,.113)
AXES=((1.,0.),(.8,-.6),(0.,1.),(.6,.8))


def corner(u,v):
    x,y=np.asarray(u).astype('uint32'),np.asarray(v).astype('uint32')
    h=(x*np.uint32(0x8da6b343))^(y*np.uint32(0xd8163841))
    h=(h^(h>>16))*np.uint32(0x7feb352d)
    h=(h^(h>>15))*np.uint32(0x846ca68b)
    return (h>>8).astype('f')*(1./16777216.)


def lattice(i,x,y):
    import bpy
    # One R32-equivalent field in memory per octave. The finest covers 230 m.
    side=(32,96,384,2048)[i]
    image=bpy.data.images.new('MI78 noise '+str(i),side,side,float_buffer=True)
    image.colorspace_settings.name='Non-Color'
    xi,yi=int(np.floor(x)),int(np.floor(y))
    idx=np.arange(side)-side//2
    pixels=np.empty((side,side,4),'f')
    pixels[:,:,:3]=corner(xi+idx[None,:],yi+idx[:,None])[:,:,None]
    pixels[:,:,3]=1.
    image.pixels.foreach_set(pixels.ravel())
    image.update()
    return image,side,x-xi,y-yi


class Graph:
    def __init__(self,material):
        self.tree=material.node_tree
        self.new=self.tree.nodes.new
        self.bs=self.tree.nodes.get('Principled BSDF')
        self.images={}
    def wire(self,dst,value):
        if isinstance(value,(int,float,tuple)):dst.default_value=value
        else:self.tree.links.new(value,dst)
    def node(self,kind,*args,mode=None,index=0):
        n=self.new('ShaderNode'+kind)
        if mode:n.operation=mode
        for dst,x in zip(n.inputs,args):self.wire(dst,x)
        return n.outputs[index]
    def scalar(self,mode,*args):return self.node('Math',*args,mode=mode)
    def mul(self,a,b):return self.scalar('MULTIPLY',a,b)
    def add(self,a,b):return self.scalar('ADD',a,b)
    def mad(self,a,b,c):return self.scalar('MULTIPLY_ADD',a,b,c)
    def smooth(self,x,lo=0.,hi=1.):
        n=self.new('ShaderNodeMapRange')
        n.interpolation_type='SMOOTHSTEP'
        for dst,y in zip(n.inputs,(x,lo,hi,0.,1.)):self.wire(dst,y)
        return n.outputs[0]
    def split(self,a):
        n=self.new('ShaderNodeSeparateXYZ')
        self.wire(n.inputs[0],a)
        return tuple(n.outputs)
    def vec(self,x,y,z=0.):return self.node('CombineXYZ',x,y,z)
    def dot(self,a,b):return self.node('VectorMath',a,b,mode='DOT_PRODUCT',index='Value')
    def normal(self,v):return self.node('VectorMath',v,mode='NORMALIZE')
    def color(self,a,b,w=1.,mode='MULTIPLY'):
        n=self.new('ShaderNodeMixRGB')
        n.blend_type=mode
        for dst,y in zip(n.inputs,(w,a,b)):
            if dst.type=="RGBA" and isinstance(y,(float,int)):y=(y,)*3
            self.wire(dst,(*y,1.) if isinstance(y,tuple) else y)
        return n.outputs[0]
    def mix(self,a,b,w):return self.color(a,b,w,'MIX')
    def sample(self,img,uv):
        n=self.new('ShaderNodeTexImage')
        n.image=img
        self.wire(n.inputs['Vector'],uv)
        return n.outputs['Color']
    def texture(self,path,normal=False):
        import bpy
        img=bpy.data.images.load(str(path),check_existing=True)
        if normal:img.colorspace_settings.name='Non-Color'
        self.images[path.name]=sha256(path.read_bytes()).hexdigest()
        return img


def noise(g,origin,position,pixel):
    # Axes are rows of the WorldCM transform in metres. Blender X is mirrored.
    values=[]
    for i,(size,(a,b)) in enumerate(zip(SCALES,AXES)):
        ux,uy=a/size,b/size
        vx,vy=-uy,ux
        x,y=origin[:2]
        image,side,du,dv=lattice(i,ux*x+uy*y,vx*x+vy*y)
        def coord(a,b,offset):
            u=g.add(g.dot(position,(-a,b,0.)),offset)
            t=g.add(g.scalar('FLOOR',u),g.smooth(g.scalar('FRACT',u)))
            return g.mad(t,1./side,.5+.5/side)
        uv=g.vec(coord(ux,uy,du),coord(vx,vy,dv))
        value=g.split(g.sample(image,uv))[0]
        fade=g.smooth(pixel,.18*size,.82*size)
        values.append(g.mul(g.add(value,-.5),g.mad(fade,-1.,1.)))
    return values


def root_cells(origin,path):
    """Unpack exactly the RGBA8 rows written by ForestCells.py, without sRGB or premultiplication."""
    import zlib
    from ForestCells import ASSET_OFFSET,COLS,HEADER,WIDTH,HEIGHT,SITE,START,CELL
    png=path.read_bytes()
    if png[ASSET_OFFSET+4:ASSET_OFFSET+8]!=b'IDAT':
        raise ValueError('check ForestCells.py PNG layout')
    raw=zlib.decompress(png[ASSET_OFFSET+8:])
    rows=np.frombuffer(raw,'u1').reshape(HEIGHT,WIDTH*4+1)
    if rows[:,0].any():raise ValueError('expected unfiltered lookup rows')
    buf=rows[:,1:].copy().tobytes()
    header=np.frombuffer(buf,'<u4',HEADER)
    counts=(header>>24)-1
    layers=[]
    for k in range(int(counts.max())):
        data=np.full((COLS,COLS,4),(1.e4,1.e4,1.e4,.25),dtype='f')
        for at in np.flatnonzero(counts>k):
            j,i=divmod(int(at),COLS)
            # Loads are point samples in UE. Unpack once and perform the exact
            # distance and overlap calculations per shading point in Cycles.
            offset=(int(header[at])&0xffffff)+k
            x,y,z,scale,kind=SITE.unpack_from(buf,4*HEADER+offset*SITE.size)
            x=START+i*CELL+(x-14000)/4000.
            y=START+j*CELL+(y-14000)/4000.
            z=(z-32768)*.001
            data[j,i]=(origin[0]-x,y-origin[1],z-origin[2],.0025*scale+.5*(kind>=8))
        layers.append(data)
    return layers,START,CELL


def forest(g,position,path,origin,scatter):
    import bpy
    forest=collar=0.
    layers,start,cell=root_cells(origin,path)
    for k,values in enumerate(layers):
        side=len(values)
        image=bpy.data.images.new('Stems '+str(k),side,side,float_buffer=True,alpha=True)
        image.colorspace_settings.name='Non-Color'
        image.alpha_mode='CHANNEL_PACKED'
        image.pixels.foreach_set(values.ravel())
        image.update()
        t=g.new('ShaderNodeTexImage')
        t.image=image
        t.interpolation='Closest'
        x,y,_=g.split(position)
        inv=1./(cell*side)
        u=g.mad(x,-inv,(origin[0]-start)*inv)
        v=g.mad(y,inv,(origin[1]-start)*inv)
        g.wire(t.inputs['Vector'],g.vec(u,v))
        dx,dy,dz=g.split(g.node('VectorMath',position,t.outputs['Color'],mode='SUBTRACT'))
        spruce=g.scalar('GREATER_THAN',t.outputs['Alpha'],.5)
        scale=g.mad(spruce,-2.,g.mul(t.outputs['Alpha'],4.))
        distance=g.scalar('DIVIDE',g.scalar('SQRT',g.mad(dx,dx,g.mul(dy,dy))),scale)
        radius=g.mad(spruce,.34,g.add(1.04,scatter))
        height=g.mad(g.smooth(g.scalar('ABSOLUTE',dz),.20,.4),-1.,1.)
        def strongest(existing,lo,hi):
            cover=g.mul(g.mad(g.smooth(distance,lo,hi),-1.,1.),height)
            return g.scalar('MAXIMUM',cover,existing)
        forest=strongest(forest,.19,radius)
        collar=strongest(collar,.23,.55)
    return forest,collar


def ground(material,root,row,origin,path):
    g=Graph(material)
    mul,add,mad,smooth,split,color,mix=g.mul,g.add,g.mad,g.smooth,g.split,g.color,g.mix
    geometry=g.new('ShaderNodeNewGeometry').outputs
    position=geometry['Position']
    spacing=g.new('ShaderNodeValue').outputs[0]
    camera=g.new('ShaderNodeCameraData')
    view=g.scalar('ABSOLUTE',g.dot(geometry['Incoming'],geometry['True Normal']))
    grazing=g.scalar('MAXIMUM',view,.01)
    pixel=mul(mul(camera.outputs['View Distance'],spacing),g.scalar('DIVIDE',1.,grazing))
    fx,fy,fz,fw=noise(g,origin,position,pixel)
    vertex=g.new('ShaderNodeVertexColor')
    vertex.layer_name='Source'
    raw,shade,sand=split(vertex.outputs['Color'])
    u,v,_=split(g.new('ShaderNodeTexCoord').outputs['UV'])
    # Both sample locations and normals are transformed to OpenGL UV space.
    x=mul(.83,mad(u,.788,mul(v,-.616)))
    y=mul(.83,mad(u,.616,mul(v,.788)))
    mix_a=smooth(mad(fz,.48,mad(fy,.52,.5)),.28,.72)
    mix_b=smooth(mad(fx,.32,mad(fy,-.68,.5)),.31,.69)
    def material_pair(base,normal,ratio,w):
        plain=g.vec(mul(u,ratio),mul(v,ratio))
        turned=g.vec(mad(x,ratio,.37),mad(y,ratio,.11))
        rgb=g.texture(root/(row[base]+'.png'))
        n=g.texture(root/(row[normal]+'.png'),True)
        def slope(p):
            a,b,_=split(g.sample(n,p))
            a,b=mad(a,2.,-1.),mad(b,2.,-1.)
            d=g.scalar('SUBTRACT',1.,mad(a,a,mul(b,b)))
            scale=g.scalar('INVERSE_SQRT',g.scalar('MAXIMUM',.09,d))
            return mul(a,scale),mul(b,scale)
        a,b=slope(plain)
        c,d=slope(turned)
        back=g.vec(mad(c,.788,mul(d,.616)),mad(c,-.616,mul(d,.788)))
        return mix(g.sample(rgb,plain),g.sample(rgb,turned),w),mix(g.vec(a,b),back,w)
    grass,n_grass=material_pair('base','normal',1.,mix_a)
    yard,n_yard=material_pair('yardBase','yardNormal',.27/.42,mix_b)
    soil,n_soil=material_pair('mudBase','mudNormal',.36/.42,mix_a)
    height=g.dot(soil,(.33,.45,.22))
    hay0=mad(fx,.52,mad(fz,.35,mad(fw,.13,.5)))
    hay=smooth(mad(shade,-.19,mad(add(split(yard)[1],-.23),.32,hay0)),.35,.65)
    mud0=mad(fy,.73,mad(fz,.29,mad(fw,.14,raw)))
    mud=smooth(mad(add(height,-.105),.75,mud0),.42,.60)
    turf=mix(color(grass,(.60,.84,.67)),color(yard,(.44,.43,.44)),hay)
    turf=mix(g.dot(turf,(.30,.59,.11)),turf,.78)
    turf=color(turf,mad(fx,.15,mad(fz,.31,mad(fw,.28,1.))))
    earth=color(soil,(.58,.54,.50))
    beach=color((.27,.23,.165),mad(split(soil)[0],1.60,.60))
    albedo=color(mix(mix(turf,earth,mud),beach,sand),mad(shade,-.20,1.))
    rough=mad(fw,.05,min(row['roughness'],.955))
    detail=mix(mix(color(n_grass,1.12),n_yard,hay),color(n_soil,.90),mud)
    detail=mix(detail,color(n_soil,.55),sand)
    if path:
        yard_g=split(yard)[1]
        scatter=mad(.38,fz,mad(.24,fw,mad(.31,add(height,-.105),mul(.17,add(yard_g,-.23)))))
        scatter=g.scalar('MAXIMUM',-.36,g.scalar('MINIMUM',.26,scatter))
        cover,collar=forest(g,position,path,origin,scatter)
        land=mad(sand,-1.,1.)
        litter=mul(cover,land)
        fleck=smooth(mad(.15,fw,mad(-.09,fy,yard_g)),.13,.34)
        needles=color(yard,(.44,.285,.165))
        floor=mix(color(soil,(.51,.398,.282)),needles,mad(fleck,.38,.19))
        floor=color(floor,mul(mad(.17,fz,mad(.21,fw,.90)),mad(shade,-.14,1.)))
        albedo=color(mix(albedo,floor,litter),mad(mul(collar,land),-.32,1.))
        detail=mix(detail,color(color(n_soil,.88),color(n_yard,.43),1.,'ADD'),litter)
    nx,ny,_=split(detail)
    normal=g.normal(g.vec(nx,ny,1.))
    encoded=color(color(normal,.5),(.5,.5,.5),1.,'ADD')
    bump=g.new('ShaderNodeNormalMap')
    g.wire(bump.inputs['Color'],encoded)
    g.wire(g.bs.inputs['Normal'],bump.outputs[0])
    g.wire(g.bs.inputs['Roughness'],rough)
    g.wire(g.bs.inputs['Base Color'],albedo)
    return spacing,g.images


def meadow(path,data,world,place,centers=None,grass=False,allow_empty=False):
    plants=np.array(json.loads(path.read_bytes()))
    centers=centers or [(-1602.4032,-1235.6768),(-1602.73,-1235.97),(-1560.,-1263.5),(-1587.,-1206.)]
    if grass:
        centers=centers+[(-1592.2155,-1230.3405),(-1566.4,-1238.7)]
    limit=26. if grass else 18.
    distance=np.linalg.norm(plants[:,None,:2]-np.array(centers),axis=2)
    use=plants[distance.min(1)<=limit]
    if len(plants)==0 or (not len(use) and not allow_empty):raise ValueError('expected populated Flora export')
    for i,name in enumerate(world['meadow']):
        p=use[use[:,6]==i]
        if len(p):place(data/'meshes'/(name+'.p35'),p[:,:3],p[:,3],p[:,[4,4,5]])
    return dict(visible=len(use),exported=len(plants),limit_m=limit,centers=centers,
                instances_sha256=sha256(path.read_bytes()).hexdigest(),
                source_sha256=sha256((data/'runtime/flora.bin').read_bytes()).hexdigest())


def render(manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark,inspection
    origin=manifest['origin_m']
    bark(mats[61],origin).default_value=0.
    foliage(mats[62],origin).default_value=0.
    manifest['stem_count']=len(roots)
    manifest['stems_sha256']=sha256(json.dumps(roots).encode()).hexdigest()
    from ForestCells import ASSET
    grass='sites_sha256' in lawn
    path=(cells or ASSET) if grass or stage=='After' else None
    spacing,images=ground(mats[78],data/'textures',rows[78],origin,path)
    fill=inspection(scene)
    manifest['fixed'].update({k:v['after'] for k,v in manifest.pop('trees').items()})
    manifest['inspection']=dict(size_m=fill.data.size,watts=fill.data.energy)
    manifest['comparison']=stage
    if path:manifest['tree_texture_sha256']=sha256(path.read_bytes()).hexdigest()
    manifest['mi78']=dict(textures=images,wetness=0.,formula='P35 Ground, Cycles approximation')
    manifest['grass_limit_m']=lawn['limit_m']
    manifest['meadow']=lawn
    cameras={
        'foot':([30.4032,-13.6768,1.35],[30.33,-12.84,1.18],26.),
        'under':([30.73,-13.97,1.35],[30.04,-13.08,1.18],26.),
        'lane':([-12.,-41.5,2.45],[-6.7,-45.3,1.45],38.),
        'stand':([15.,16.,2.45],[30.,12.,.9],60.),
    }
    if grass:
        cameras['bend']=([20.2155,-8.3405,2.47],[22.,.4,1.68],25.)
        cameras['moved']=([-5.6,-16.7,2.1],[-2.83,-15.83,1.56],31.)
    for name,(eye,target,lens) in cameras.items():
        obj.location=eye
        obj.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens
        spacing.default_value=36./(manifest['width']*lens)
        fill.hide_render=name not in ('foot','under')
        fill.location=Vector(eye)+obj.rotation_euler.to_quaternion()@Vector((.36,.15,0.))
        fill.rotation_euler=(Vector(target)-fill.location).to_track_quat('-Z','Y').to_euler()
        manifest['views'][name]=dict(eye=eye,target=target,lens_mm=lens,fill=None if fill.hide_render else list(fill.location))
        scene.render.filepath=str(out/(stage+'_'+name+'.jpg'))
        bpy.ops.render.render(write_still=True)


def board(folder):
    from SpruceLight import draw_board
    before,after=(json.loads((folder/stage/'manifest.json').read_bytes()) for stage in ('Before','After'))
    lookup=after.pop('tree_texture_sha256')
    if before.pop('comparison')!='Before' or after.pop('comparison')!='After' or before!=after:
        raise ValueError('expected matching geometry, grass, cameras and lighting')
    captions={'foot':'01    Ель №85    /    Комель у земли',
              'under':'02    Под нижними ветвями    /    Граница подстилки',
              'lane':'03    Молодёжная улица    /    Берёза у ограды',
              'stand':'04    С уровня водителя    /    Ели на обочине'}
    if list(before['views'])!=list(captions) or len(before['mi78']['textures'])!=6:
        raise ValueError('check the four MI78 views and six source textures')
    before['normal_source']='P35M custom normals on MI78, MI194 and spruces'
    before['after_tree_texture_sha256']=lookup
    titles={'Before':'ДО     /     Исходный грунт','After':'ПОСЛЕ     /     Подстилка под деревьями'}
    draw_board(folder,before,titles,captions,'Грунт под деревьями','Soil.jpg',
               'MI78    /    Одинаковые камеры, свет и геометрия. Под елью включена мягкая подсветка.',
               'P35M    /    Сухой грунт и растения из flora.bin в радиусе 18 м.',
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    board(parser.parse_args().folder)
