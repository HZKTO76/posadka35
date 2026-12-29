"""MI79 paired diagnostic on the two exported P35M details.
From unreal/, with the TreePreview and YardRun inputs and raw paired meshes at
Saved/Fences/{Before,After}/detail_{15,34}.p35, plus the dry MI_Fence sources:

d=Saved/FencePreview
mkdir -p "$d"
cp Saved/TreeYardPreview/Flora.json "$d/"
for stage in Before After; do
    for site in fence15 fence34; do
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/TreePreview/Porches --soil "$stage" --meadow "$d/Flora.json" --tree-cells Saved/TreeYard/t_tree_cells.png --tree-clear "$site" --tree-moves Saved/TreeYard/YardMoves.csv --fences Saved/Fences --fence-metal Content/Python/Fence --width 720 --samples 40 --instances 38 --ev .15 --out "$d/Final/$site/$stage"
    done
done
python3 -B Tests/FencePreview.py "$d/Final"

Optional reference using the twelve-sector geometry for a second screw pair:
blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/TreePreview/Porches --soil After --meadow "$d/Flora.json" --tree-cells Saved/TreeYard/t_tree_cells.png --tree-clear fence15 --tree-moves Saved/TreeYard/YardMoves.csv --fences Saved/FenceStudy/Reference12 --fence-metal Content/Python/Fence --width 720 --samples 40 --instances 38 --ev .15 --fastener-only --out "$d/Reference/fence15/After"
python3 -B Tests/FencePreview.py "$d/Final" --reference "$d/Reference/fence15/After"
All screw views use 128 samples. The four other views follow --samples.

The camera rays cull back faces of the selected MI79 section on both sides.
Original M_Street is approximated by its colour, normal and constants without
world-space weathering. Dry M_Fence uses its four vertex tags, both original
PNG sources and the local finish, without UE, Nanite, BC compression or wind.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from hashlib import sha256
from pathlib import Path
import json
import numpy as np


def shader(material,stage,root,old):
    from SoilPreview import Graph
    g=Graph(material)
    back=g.new('ShaderNodeNewGeometry').outputs['Backfacing']
    camera=g.new('ShaderNodeLightPath').outputs['Is Camera Ray']
    mask=g.node('MixShader',g.mul(back,camera),g.bs.outputs[0],g.node('BsdfTransparent'))
    g.wire(g.tree.nodes.get('Material Output').inputs['Surface'],mask)
    if stage=='Before':
        return {p.name:sha256(p.read_bytes()).hexdigest() for p in old}
    base=g.texture(root/'FenceBase.png')
    base.alpha_mode='CHANNEL_PACKED'
    normal=g.texture(root/'FenceNormal.png',True)
    u,v,_=g.split(g.new('ShaderNodeTexCoord').outputs['UV'])
    uv=g.vec(u,g.node('Clamp',v,.0005,.9995))
    t=g.new('ShaderNodeTexImage')
    t.image=base
    g.wire(t.inputs['Vector'],uv)
    pigment=t.outputs['Color']
    metal_rough=t.outputs['Alpha']
    vc=g.new('ShaderNodeVertexColor')
    vc.layer_name='Source'
    sheet,frame,steel=(g.scalar('GREATER_THAN',vc.outputs['Alpha'],a/255.) for a in (192.,96.,48.))
    def tagged(panel,rail,screw,seal):
        return g.mix(g.mix(g.mix(seal,screw,steel),rail,frame),panel,sheet)
    rgb=tagged(pigment,g.mix(.49,pigment,.58),(.83,.85,.86),1.)
    rough=tagged(metal_rough,g.mad(metal_rough,.55,.53-.55*.48),.34,.79)
    metal=tagged(g.mad(g.smooth(metal_rough,.55,.81),-.30,.30),.33,.94,0.)
    strength=tagged(1.,.55,.20,.14)
    g.wire(g.bs.inputs['Base Color'],g.color(rgb,vc.outputs['Color']))
    g.wire(g.bs.inputs['Roughness'],g.node('Clamp',rough,.10,.97))
    g.wire(g.bs.inputs['Metallic'],metal)
    u,v,z=g.split(g.sample(normal,uv))
    dx=g.mul(g.mad(u,2.,-1.),strength)
    dy=g.mul(g.mad(v,2.,-1.),strength)
    dz=g.scalar('MAXIMUM',.25,g.mad(z,2.,-1.))
    mapped=g.normal(g.vec(dx,dy,dz))
    relief=g.node('NormalMap',1.,g.mix(mapped,1.,.5))
    g.wire(g.bs.inputs['Normal'],relief)
    return g.images


def compare(render,manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells,metal,fastener_only=False):
    import bpy
    from mathutils import Vector
    old=[data/'textures'/(rows[79][k]+'.png') for k in ('base','normal')]
    manifest['panel_maps']=shader(mats['panel'],stage,metal,old)
    manifest['camera_backface_culling']=True
    spacing=render(manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells,fastener_only)
    site=manifest['site']
    # A and B are the lower left/right corners of the original measured panel.
    # Local axes are metres along the fence, towards its front and down from the top.
    if site=='fence15':
        a,b=np.array([[-.1982640625,.085425390625,-.04869838867],[1.60195322266,1.96138730469,-.06988460693]])
        views={
            'screw':((.099,.106,.145),(2.6/11.,.005,.18),73.),
            'ridge':((-.19,.162,-.06),(.185,.0,.046),40.),
        }
    else:
        a,b=np.array([[-1.708122265625,.14867890625,-.02559383011],[.8918484375,.14867890625,-.06606895065]])
        views={'post':((1.38,-.78,-.15),(2.38,-.04,.225),38.)}
    along=(b-a)/np.linalg.norm((b-a)[:2])
    side=np.array([along[1],-along[0],0.])
    def position(u,offset,down):
        return (a+along*u+side*offset+[0.,0.,1.85-down]).tolist()
    fill=scene.objects['Inspection']
    for name,(eye,target,lens) in views.items():
        if fastener_only and name!='screw':continue
        p,q=position(*eye),position(*target)
        obj.location=p
        obj.rotation_euler=(Vector(q)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens
        spacing.default_value=36./(manifest['width']*lens)
        size=(Vector(p)-Vector(q)).length
        fill.location=Vector(p)+Vector((.18*size,.13*size,.33*size))
        fill.rotation_euler=(Vector(q)-fill.location).to_track_quat('-Z','Y').to_euler()
        fill.data.size=.9*size
        fill.data.energy=6.*size*size
        manifest['views'][name]=dict(eye=p,target=q,lens_mm=lens,watts=fill.data.energy,
                                     disc_m=fill.data.size,position=list(fill.location))
        scene.cycles.samples=128 if name=='screw' else manifest['samples']
        manifest['views'][name]['samples']=scene.cycles.samples
        scene.render.filepath=str(out/f'{stage}_{name}.jpg')
        bpy.ops.render.render(write_still=True)


def board(folder):
    import shutil
    from SpruceLight import draw_board
    titles={'Before':'ДО     /     Односторонний лист','After':'ПОСЛЕ     /     Профиль и каркас'}
    captions={
        'fence15':'01    Лицевая сторона    /    Ограда у штакетника',
        'fence34':'02    Обратная сторона    /    Модель отсечения задних граней в Cycles',
        'screw':'03    Верхнее крепление    /    Оцинкованная головка и уплотнение',
        'ridge':'04    Кромка    /    Сечение листа на просвет',
        'post':'05    Изнутри двора    /    Стойка и верхняя перемычка',
    }
    common,sites={},{}
    for site,names in [('fence15',('fence15','screw','ridge')),('fence34',('fence34','post'))]:
        changes={}
        mesh='detail_'+site[5:]
        for stage in titles:
            src=folder/site/stage
            m=json.loads((src/'manifest.json').read_bytes())
            if (m.pop('comparison')!=stage or m['site']!=site or tuple(m['views'])!=names
                    or not m['camera_backface_culling'] or not m['inspection']):
                raise ValueError('expected the fence, matching camera and light')
            changed=dict(mesh=m['meshes'].pop(mesh),maps=m.pop('panel_maps'),
                         scene_triangles=m.pop('triangles'))
            changes[stage]=changed
            if sites.setdefault(site,m)!=m:
                raise ValueError('only the fence asset and its maps may change')
            for key in ('width','samples','source','seed','lookup'):
                if common.setdefault(key,m[key])!=m[key]:raise ValueError(key)
            (folder/stage).mkdir(exist_ok=True)
            for name in names:
                shutil.copyfile(src/f'{stage}_{name}.jpg',folder/stage/f'{stage}_{name}.jpg')
        b,a=changes['Before'],changes['After']
        if (b['mesh']['sha256']==a['mesh']['sha256'] or a['maps']==b['maps']
                or a['scene_triangles']<=b['scene_triangles']
                or a['scene_triangles']-b['scene_triangles']!=a['mesh']['triangles']-b['mesh']['triangles']):
            raise ValueError('expected an isolated change to the paired detail mesh and fence maps')
        sites[site]['changes']=changes
    for stage in titles:
        if sites['fence15']['changes'][stage]['maps']!=sites['fence34']['changes'][stage]['maps']:
            raise ValueError('material maps must match across the two yards')
    common.update(macro_samples=sites['fence15']['views']['screw']['samples'],sites=sites,triangles={s:[c['scene_triangles'] for c in m['changes'].values()] for s,m in sites.items()})
    draw_board(folder,common,titles,captions,'Ограды дворов','Fences.jpg',
               'P35M    /    Одни и те же камеры, свет и деревья. На обратной стороне смоделировано отсечение граней.',
               'Сухие материалы    /    Без Nanite. Отсечение ещё не проверено в UE.',
               'BC-сжатия',grouped=True)



def fastener_pair(folder,reference):
    import shutil
    from SpruceLight import draw_board
    result=folder/'Fastener'
    result.mkdir(exist_ok=True)
    titles={'12':'12 секторов     /     Исходная шайба','28':'28 секторов     /     Сглаженный обод'}
    stages={}
    compare=None
    for key,path in zip(titles,(reference,folder/'fence15'/'After')):
        m=json.loads((path/'manifest.json').read_bytes())
        screw=m['views']['screw']
        if m['comparison']!='After' or m['site']!='fence15' or screw['samples']!=128:
            raise ValueError('the fastener pair requires the dry fence15 macro at 128 samples')
        m['views']={'screw':screw}
        m['samples']=screw['samples']
        stages[key]=dict(mesh=m['meshes'].pop('detail_15'),triangles=m.pop('triangles'))
        if compare is not None and compare!=m:raise ValueError('expected the same camera and materials')
        compare=m
        shutil.copyfile(path/'After_screw.jpg',result/f'{key}_screw.jpg')
    diff=stages['28']['triangles']-stages['12']['triangles']
    if diff<=0 or diff!=stages['28']['mesh']['triangles']-stages['12']['mesh']['triangles']:
        raise ValueError('expected higher tessellation of the fastener')
    compare.update(stages=stages,triangles={k:v['triangles'] for k,v in stages.items()})
    draw_board(result,compare,titles,{'screw':'01    Верхняя точка крепления    /    Винт, цинковая шайба и уплотнение'},
               'Крепёж ограды','Fastener.jpg',
               'P35M    /    Одинаковые камера, освещение и материал. По 128 отсчётов на пиксель.',
               'Обе версии из экспорта геометрии. Без Nanite, проверка UE впереди.',
               'BC-сжатия')


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('--reference',type=Path,help='Output folder of the dry twelve-sector reference macro')
    args=cli.parse_args()
    board(args.folder)
    if args.reference:fastener_pair(args.folder,args.reference)
