"""MI167 in-game P35M comparison, Blender Cycles. No UE/BC/streaming or flow.
After StreamFit.cpp, Walk and Collar, from unreal/:
d=Saved/StreamFit
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --before-stream 498.62 421.78 546.95 343.33 647.23 255.15 "$d/Flora.json"
blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/StreamPreview.py -- "$d" --width 720 --samples 32
python3 -B Tests/StreamPreview.py "$d"
Placements © OpenStreetMap contributors, ODbL 1.0. Heights from P35M only.
"""
from pathlib import Path
import argparse
import json
import math
import struct
import sys

import numpy as np

sys.path.insert(0,str(Path('Tests').resolve()))
from StadiumPreview import digest,entries
from SpruceLight import draw_board

ORIGIN=np.array([572.,338.,0.])
ROT=np.diag([-1.,1.,1.])
TARGETS=np.array([[498.62,421.78],[546.95,343.33],[647.23,255.15]])
CAMERAS={
    'arch':((482.,418.,12.),(498.6,421.8,1.67),29.),
    'rail':((522.,320.,28.),(552.,337.,2.47),27.),
    'lenina':((628.,245.,14.),(647.2,255.2,2.41),28.),
    'bank':((581.,310.,3.44),(576.,308.,2.1),30.),
    'low':((637.,256.,3.45),(641.,260.,2.25),32.),
}
BANK_CAMERAS={k:CAMERAS[k] for k in ('rail','lenina')}
BANK_CAMERAS['birch']=((633.35,261.75,4.31),(638.1,263.7,2.77),26.)
DATA=Path('Content/PosadkaData')


def source(path):
    raw=path.read_bytes()
    magic,revision,count=struct.unpack_from('<4s2I',raw)
    if (magic,revision)!=(b'P35M',1):raise ValueError(path)
    off=12
    for _ in range(count):
        mat,n,m=struct.unpack_from('<3I',raw,off)
        off+=12
        v=np.frombuffer(raw,'<f4',n*9,off).reshape(n,9)
        col=np.frombuffer(raw,'u1',n*36,off).reshape(n,36)[:,32:]
        off+=36*n
        f=np.frombuffer(raw,'<u4',m,off).reshape(-1,3)
        off+=4*m
        if f.max()>=n:raise ValueError(path)
        yield mat,v[:,:3],v[:,3:6],v[:,6:8],col,f
    if off!=len(raw):raise ValueError(path)


def render(args):
    import bpy
    from mathutils import Vector
    from ForestCells import coordinates
    from SoilPreview import ground
    from SpruceBarkViews import bark
    from SpruceLight import foliage

    world=json.loads((DATA/'runtime/world.json').read_bytes())
    rows=json.loads((DATA/'materials.json').read_bytes())
    sites=coordinates(args.sites/'Sites.csv')
    shrubs=entries(args.sites/'ShrubMoves.csv')
    bank=entries(args.bank/'BankMoves.csv') if args.bank else {}
    seen=[]
    if args.bank and (not args.stream_flora or not args.bank_stage or len(bank)!=22):
        raise ValueError('paired bank views require the fitted stream and shared P35F')
    assets={}
    materials={}
    waters={'Before':[],'After':[]}
    triangles={'common':0,'Before':0,'After':0}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=args.samples
    scene.cycles.use_adaptive_sampling=False
    scene.cycles.use_denoising=False
    scene.cycles.seed=167
    scene.cycles.max_bounces=3
    scene.cycles.transparent_max_bounces=24
    scene.cycles.glossy_bounces=1
    scene.cycles.sample_clamp_indirect=3.
    scene.render.use_persistent_data=True
    scene.render.resolution_x=args.width
    scene.render.resolution_y=round(args.width*9/16)
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='JPEG'
    scene.render.image_settings.quality=97
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.36
    sky=scene.world=bpy.data.worlds.new('Day')
    sky.use_nodes=True
    texture=sky.node_tree.nodes.new('ShaderNodeTexSky')
    texture.sky_type='NISHITA'
    texture.sun_disc=False
    texture.sun_elevation=math.radians(39.)
    texture.sun_rotation=math.radians(217.)
    bg=sky.node_tree.nodes.get('Background')
    sky.node_tree.links.new(texture.outputs[0],bg.inputs[0])
    bg.inputs[1].default_value=.39
    sun=bpy.data.lights.new('Sun','SUN')
    sun.energy=3.4
    sun.angle=math.radians(5.)
    sun.color=(1.,.945,.875)
    lamp=bpy.data.objects.new('Light',sun)
    scene.collection.objects.link(lamp)
    lamp.rotation_euler=Vector((-.62,.83,-.95)).to_track_quat('-Z','Y').to_euler()

    def material(mi):
        if mi in materials:return materials[mi]
        row=rows[mi]
        m=materials[mi]=bpy.data.materials.new(f'MI_{mi}')
        m.use_nodes=True
        tree=m.node_tree
        add,link=tree.nodes.new,tree.links.new
        bs=tree.nodes.get('Principled BSDF')
        bs.inputs['Roughness'].default_value=.714 if mi==63 else row['roughness']
        bs.inputs['Metallic'].default_value=row['metallic']
        vc=add('ShaderNodeVertexColor')
        vc.layer_name='Source'
        col=vc.outputs[0]
        def image(key):
            t=add('ShaderNodeTexImage')
            t.image=bpy.data.images.load(str(DATA/'textures'/(row[key]+'.png')),check_existing=True)
            return t
        if row['base']:
            t=image('base')
            mix=add('ShaderNodeMixRGB')
            mix.blend_type='MULTIPLY'
            mix.inputs[0].default_value=1.
            link(col,mix.inputs[1])
            link(t.outputs[0],mix.inputs[2])
            col=mix.outputs[0]
            if row['type']=='Cutout':
                gate=add('ShaderNodeMath')
                gate.operation='GREATER_THAN'
                gate.inputs[1].default_value=.33
                link(t.outputs[1],gate.inputs[0])
                link(gate.outputs[0],bs.inputs['Alpha'])
        if row['normal']:
            t=image('normal')
            t.image.colorspace_settings.name='Non-Color'
            n=add('ShaderNodeNormalMap')
            n.inputs['Strength'].default_value=.8
            link(t.outputs[0],n.inputs['Color'])
            link(n.outputs[0],bs.inputs['Normal'])
        if mi==167:
            if (row['type'],row['opacity'],row['roughness'])!=('Glass',.93,.05):raise ValueError('MI167')
            bs.inputs['Alpha'].default_value=row['opacity']
        link(col,bs.inputs['Base Color'])
        return m

    def place(path,centers,yaw,scale,replacement=False):
        if not len(yaw):return
        count=len(yaw)
        key=path.as_posix()
        if key not in assets:assets[key]=digest(path)
        rot=np.zeros((count,3,3))
        c,s=np.cos(yaw),np.sin(yaw)
        rot[:,0,0]=rot[:,1,1]=c
        rot[:,0,1]=s
        rot[:,1,0]=-s
        rot[:,2,2]=1.
        transform=(rot*scale[:,:,None])@ROT
        for mi,pos,n,uv,col,f in source(path):
            stage='After' if replacement else 'Before' if mi==167 else 'common'
            if replacement and mi!=167:raise ValueError('unexpected extra material')
            if path.stem.startswith(('city_','detail_')):
                xy=pos[:,:2]*.01+centers[0,:2]
                lo,hi=xy[f].min(1),xy[f].max(1)
                keep=((lo<=TARGETS.max(0)+95.)&(hi>=TARGETS.min(0)-95.)).all(1)
                if not keep.any():continue
                idx,ids=np.unique(f[keep].ravel(),return_inverse=True)
                pos,n,uv,col=pos[idx],n[idx],uv[idx],col[idx]
                f=ids.reshape(-1,3)
            v=((pos*.01)@transform+((centers-ORIGIN)@ROT)[:,None,:]).reshape(-1,3)
            index=(f[None]+np.arange(count)[:,None,None]*len(pos)).astype('i').reshape(-1,3)
            u=np.tile(uv,(count,1))
            u[:,1]=1.-u[:,1]
            rgba=np.tile(col,(count,1)).astype('f')/255.
            if rows[mi].get('meadow'):
                h=np.clip((1.-u[:,1])/.28,0.,1.)
                rgba[:,:3]*=(.77+.23*h*h*(3.-2.*h))[:,None]
            mesh=bpy.data.meshes.new(f'{path.stem}_{mi}')
            mesh.vertices.add(len(v))
            mesh.vertices.foreach_set('co',v.astype('f').ravel())
            mesh.loops.add(index.size)
            mesh.loops.foreach_set('vertex_index',index.ravel())
            mesh.polygons.add(len(index))
            mesh.polygons.foreach_set('loop_start',np.arange(0,index.size,3,dtype='i'))
            mesh.update(calc_edges=True)
            if mi in (61,62,78,167,194):
                normal=(n@np.linalg.inv(transform).transpose(0,2,1)).reshape(-1,3)
                normal/=np.linalg.norm(normal,axis=1)[:,None]
                if not np.isfinite(normal).all():raise ValueError('normals')
                mesh.polygons.foreach_set('use_smooth',np.ones(len(index),dtype=bool))
                mesh.normals_split_custom_set_from_vertices(normal.tolist())
            tex=mesh.uv_layers.new(name='UV0')
            tex.data.foreach_set('uv',u[index.ravel()].astype('f').ravel())
            attr=mesh.color_attributes.new(name='Source',type='FLOAT_COLOR',domain='POINT')
            attr.data.foreach_set('color',rgba.ravel())
            mesh.materials.append(material(mi))
            obj=bpy.data.objects.new(mesh.name,mesh)
            scene.collection.objects.link(obj)
            triangles[stage]+=len(index)
            if mi==167:waters[stage].append(obj)

    plants={}
    for j,tile in enumerate(world['tiles']):
        center=np.array(tile['center'])*.01
        if np.linalg.norm(np.maximum(0.,abs(center[:2]-ORIGIN[:2])-130.))>250.:continue
        for name in (tile['mesh'],tile['deco']):
            if not name:continue
            folder=args.station if name in ('city_39','detail_39') else DATA/'meshes'
            path=folder/(name+'.p35')
            place(path,center[None],np.zeros(1),np.ones((1,3)))
            after=args.root/'After'/path.name
            if after.is_file():place(after,center[None],np.zeros(1),np.ones((1,3)),True)
        for group in tile['foliage']:
            model=group['mesh']
            for i,(x,y,z,yaw,scale) in enumerate(group['instances']):
                pos=np.array([x,y,z])*.01
                if group['trunk']:
                    key=(tile['deco'] or f'tile_{j}',model,i)
                    if key not in sites:continue
                    pos=np.array(sites[key])
                elif (j,model,i) in shrubs:
                    row=shrubs[j,model,i]
                    pos=np.array([float(row['new_'+k+'_cm']) for k in 'xyz'])*.01
                key=(j,model,i)
                choose=pos
                if key in bank:
                    rec=bank[key]
                    old,new=[np.array([float(rec[stage+'_'+k+'_cm']) for k in 'xyz'])*.01
                             for stage in ('old','new')]
                    choose=old
                    if not group['trunk'] and args.bank_stage=='After':pos=new
                    expected=old if args.bank_stage=='Before' else new
                    if max(abs(pos-expected))>1.e-5:raise ValueError('incorrect bank placement')
                    if np.linalg.norm(TARGETS-choose[:2],axis=1).min()<=68.:seen.append([*key,*pos])
                if np.linalg.norm(TARGETS-choose[:2],axis=1).min()>68.:continue
                plants.setdefault(model,[]).append([*pos,np.radians(yaw),scale,scale,scale])
    for model,group in plants.items():
        folder=args.near if model in ('nature_8','nature_9','nature_10') else DATA/'meshes'
        a=np.array(group)
        place(folder/(model+'.p35'),a[:,:3],a[:,3],a[:,4:])
    meadow=args.stream_flora or args.root/'Flora.json'
    b=np.array(json.loads(meadow.read_bytes()))
    for i,model in enumerate(world['meadow']):
        a=b[b[:,6]==i]
        for start in range(0,len(a),500):
            g=a[start:start+500]
            place(DATA/'meshes'/(model+'.p35'),g[:,:3],g[:,3],g[:,[4,4,5]])
    if set(o.name.split('.')[0] for o in waters['After'])!=set(o.name.split('.')[0] for o in waters['Before']):
        raise ValueError('mismatched MI167 sections')
    print('scene',triangles,'water',len(waters['After']),flush=True)
    if 61 in materials:bark(materials[61],ORIGIN).default_value=0.
    if 62 in materials:foliage(materials[62],ORIGIN).default_value=0.
    cells=args.sites/'t_tree_cells.png'
    spacing,images=ground(materials[78],DATA/'textures',rows[78],ORIGIN,cells)
    manifest=dict(source='Blender Cycles, exported P35M, not Unreal Engine',width=args.width,
        samples=args.samples,triangles=triangles,assets=assets,sites=digest(args.sites/'Sites.csv'),
        shrubs=digest(args.sites/'ShrubMoves.csv'),cells=digest(cells),tufts=len(b),flora=digest(meadow),
        ground=images,water=rows[167],views=CAMERAS,version=bpy.app.version_string,
        seed=scene.cycles.seed,denoise=scene.cycles.use_denoising)
    folder=(args.stream_flora.parent if args.stream_flora else args.root)/args.folder
    cameras=CAMERAS
    if args.bank:
        folder=args.bank/args.folder/args.bank_stage
        cameras=BANK_CAMERAS
        manifest.update(views=cameras,bank=digest(args.bank/'BankMoves.csv'),moved=seen)
    folder.mkdir(exist_ok=True,parents=True)
    camera=bpy.data.cameras.new('Crossings')
    camera.sensor_width=36.
    obj=scene.camera=bpy.data.objects.new('Survey',camera)
    scene.collection.objects.link(obj)
    for stage in waters:
        if args.stream_flora and stage=='Before':continue
        for key,objects in waters.items():
            for asset in objects:asset.hide_render=key!=stage
        for name,(eye,aim,lens) in cameras.items():
            v,w=[Vector(((p-ORIGIN)@ROT).tolist()) for p in (eye,aim)]
            obj.location=v
            obj.rotation_euler=(w-v).to_track_quat('-Z','Y').to_euler()
            camera.lens=lens
            spacing.default_value=36./(args.width*lens)
            scene.render.filepath=str(folder/f'{args.bank_stage or stage}_{name}.jpg')
            bpy.ops.render.render(write_still=True)
    (folder/'Manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')


def board(folder):
    data=json.loads((folder/'Manifest.json').read_bytes())
    titles={'Before':'ДО     /     Вода над полотном','After':'ПОСЛЕ     /     Вода под полотном'}
    views={'arch':'01    Архангельская улица','rail':'02    Железная дорога',
           'lenina':'03    Улица Ленина','bank':'04    Кромка ручья','low':'05    Берег у дороги'}
    draw_board(folder,data,titles,views,'Ручей и три пересечения','Stream.jpg',
        'Те же камеры и освещение. Изменена только поверхность воды. Высоты взяты из игрового рельефа.',
        'Реальные меши P35M. Материал Glass приближён в Cycles.')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('root',type=Path)
    cli.add_argument('--folder',default='Views')
    cli.add_argument('--stream-flora',type=Path,help='Render only the fitted stream with this updated P35F JSON')
    cli.add_argument('--bank',type=Path,help='Folder with BankMoves.csv')
    cli.add_argument('--bank-stage',choices=('Before','After'),help='Bank comparison stage')
    cli.add_argument('--sites',type=Path,default=Path('Saved/Walk'))
    cli.add_argument('--near',type=Path,default=Path('Saved/SpruceCollar/Final/Near'))
    cli.add_argument('--station',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    cli.add_argument('--samples',type=int,default=32)
    cli.add_argument('--width',type=int,default=720)
    if '--' in sys.argv:render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
    else:
        args=cli.parse_args()
        board(args.root/args.folder)
