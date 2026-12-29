"""Two cleared stadium states in Blender Cycles, reading real P35M files.
Use the outputs from StadiumPreview.py and the current Content/Python/Pitch.
From unreal/ after compiling Tests/Pitch.cpp and Tests/Goal.cpp and placing
their three exported meshes under Saved/PitchFinal/After:

d=Saved/Pitch
s=Saved/PitchFinal
for stage in Before After; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --soil "$stage" --stadium "$d" --stadium-clear "$d/Removed.csv" --stadium-meshes "$s/After" --meadow "$d/--json.json" --tree-cells "$d/t_tree_cells.png" --width 688 --samples 24 --instances 245 --ev .05 --out "$s/Surface/$stage"
done
python3 -B Tests/StadiumSurface.py "$s/Surface" "$s/After" --reference "$d/Field/After" --initial "$d/Field/Before"

For the optional two higher-resolution After views, repeat the After command
with a different --out folder, --stadium-close --width 1024 --samples 48.
Detail frames use 1.5x the requested samples throughout, i.e. 72 for this pass.

Both stages read the same cleared P35F export and forest lookup. Camera
positions are absolute, even for macro views at the relocated goal. The
optional reference checks the four earlier views against that pass, RGB
before JPEG board assembly. Static dry preview without UE or BC compression.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import json
import numpy as np

DETAIL={
    'frame':((-564.,-28.,1.27),(-578.,-29.,.49),31.),
    'weld':((-577.84,-27.775,1.769),(-578.1275,-28.2275,1.737),63.),
    'foot':((-577.87,-27.821,-.646),(-578.1275,-28.2275,-.688),57.),
    'line':((-529.7,-26.4,-.27),(-530.,-27.,-.82),39.),
    'clay':((-525.9,-57.25,-.79),(-526.7,-57.7,-1.39),41.),
}


def surface(mats,folder):
    from SoilPreview import Graph
    g=Graph(mats['pitch'])
    # CanopyPreview has already replaced V by 1−V for Blender's UV convention.
    u,v,_=g.split(g.node('UVMap'))
    uv=g.vec(g.mul(u,.5),g.mad(v,.5,.5))
    layout=g.vec(g.mad(u,1./160.,.5),g.mad(v,1./80.,.4875))
    def texture(name,coords):
        image=g.texture(folder/(name+'.png'),not name.endswith('Base'))
        image.alpha_mode='CHANNEL_PACKED'
        tex=g.new('ShaderNodeTexImage')
        tex.image=image
        if name=='PitchLayout':tex.extension='EXTEND'
        g.wire(tex.inputs['Vector'],coords)
        return tex.outputs['Color'],tex.outputs['Alpha']
    rgb,alpha=texture('PitchLayout',layout)
    stripe,clay,wear=g.split(rgb)
    grass,leaf_rough=texture('PitchGrassBase',uv)
    cinder,track_rough=texture('PitchTrackBase',uv)
    tint=g.mix(grass,cinder,clay)
    soil=g.mul(wear,g.mad(clay,-.62,1.))
    pigment=g.mix(tint,(.15,.099,.055),soil)
    color=g.mix(g.color(pigment,g.mad(alpha,.68,.66)),(.67,.64,.525),stripe)
    g.wire(g.bs.inputs['Base Color'],color)
    rough=g.mix(leaf_rough,track_rough,clay)
    finish=g.mix(rough,(.73,.73,.73),stripe)
    g.wire(g.bs.inputs['Roughness'],g.scalar('MINIMUM',.98,g.scalar('MAXIMUM',.12,finish)))
    grass_n,_=texture('PitchGrassNormal',uv)
    track_n,_=texture('PitchTrackNormal',uv)
    r,green,_=g.split(g.mix(grass_n,track_n,clay))
    # The dry PITCH branch reads RG, attenuates the slope over bare soil,
    # then reconstructs Z. Flip DirectX Y for Blender's tangent frame.
    gain=g.mad(soil,-.48,1.)
    x=g.mul(g.mad(r,2.,-1.),gain)
    y=g.mul(g.mad(green,-2.,1.),gain)
    q=g.add(g.mul(x,x),g.mul(y,y))
    z=g.scalar('SQRT',g.scalar('MAXIMUM',.025,g.mad(q,-1.,1.)))
    tangent=g.vec(g.mad(x,.5,.5),g.mad(y,.5,.5),g.mad(z,.5,.5))
    shade=g.node('NormalMap',1.,tangent)
    g.wire(g.bs.inputs['Normal'],shade)
    h=Graph(mats['goal'])
    s,t,_=h.split(h.node('UVMap'))
    tag=h.scalar('LESS_THAN',s,-11.5)
    for key,attr in (('Roughness',h.mad(s,-1.,-12.)),('Metallic',h.add(t,-13.))):
        inp=h.bs.inputs[key]
        value=float(inp.default_value)
        h.wire(inp,h.mad(tag,h.add(attr,-value),value))
    return g.images


def compare(folder,meshes,reference):
    from PIL import Image
    from SpruceLight import draw_board
    from StadiumPreview import digest,CAMERAS,ORIGIN
    overview={
        'roof':'01    Поле и дорожка    /    Общий вид',
        'bank':'02    Поворот    /    Новая ширина дорожки и разметка',
        'track':'03    Бровка    /    Вид с прежней границы покрытий',
        'gate':'04    Линия ворот    /    Положение рамы в прежнем кадре',
        'frame':'05    Обе стойки    /    Общий вид после изменения оси поля',
    }
    detail={
        'weld':'06    Угол ворот    /    Круглая труба и сварной шов',
        'foot':'07    Стойка у земли    /    Стальной стакан и уплотнение',
        'line':'08    Газон    /    Центральная отметка',
        'clay':'09    Беговая дорожка    /    Крошка и белая линия',
    }
    titles={'Before':'ДО     /     Исходное покрытие','After':'ПОСЛЕ     /     Новое покрытие и ворота'}
    cameras={**CAMERAS,**DETAIL}
    prior=None
    states={}
    for index,stage in enumerate(titles):
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if (m.pop('comparison')!=stage or tuple(m['views'])!=tuple(cameras) or
                m['stadium']['removed']!=31 or m['stadium']['tufts']!=11190):
            raise ValueError('check the cleared plant set and camera order')
        for key,(eye,target,lens) in cameras.items():
            c=m['views'][key]
            for field,expected in (('eye',eye),('target',target)):
                world=np.array(c[field])*[-1.,1.,1.]+ORIGIN
                if not np.allclose(expected,world,rtol=0.,atol=1.e-5) or c['lens_mm']!=lens:
                    raise ValueError('incorrect camera '+key)
        tiles={key:m['meshes'].pop(key) for key in ('city_66','detail_14','detail_66')}
        root=meshes if index else Path('Content/PosadkaData/meshes')
        if any(tile['sha256']!=digest(root/(key+'.p35')) for key,tile in tiles.items()):
            raise ValueError('different P35M data')
        maps=m.pop('surface',{})
        if len(maps)!=index*5 or any(digest(Path('Content/Python/Pitch')/k)!=v for k,v in maps.items()):
            raise ValueError('surface map mismatch')
        total=m.pop('triangles')
        if total!=sum(t['triangles'] for t in {**m['meshes'],**tiles}.values()):
            raise ValueError('triangle count')
        states[stage]=dict(meshes=tiles,triangles=total,textures=maps)
        if prior and m!=prior:raise ValueError('other scene data changed')
        prior=m
    if reference:
        for key in CAMERAS:
            with Image.open(reference/f'After_{key}.jpg') as a, Image.open(folder/'Before'/f'Before_{key}.jpg') as b:
                if a.size!=b.size or a.tobytes()!=b.tobytes():raise ValueError('different baseline '+key)
    prior.update(stages=states,triangles=[s['triangles'] for s in states.values()],
                 grass_limit_m=[55,55,55,55,100,30],
                 grass_union_xy_m=[[-531,-26],[-590,-47],[-590,-17],[-472,-10],[-472,-40]])
    output={}
    decoded={}
    for captions,heading,file in ((overview,'Поле и ворота','Pitch.jpg'),(detail,'Детали стадиона','Details.jpg')):
        draw_board(folder,dict(prior),titles,captions,heading,file,
                   'P35M    /    В каждой паре одинаковые камеры, свет и растительность. Положение ворот изменилось.',
                   'Сухие материалы. Без Nanite и проверки в движке.','BC-сжатия',grouped=True)
        data=json.loads((folder/'Pairs.json').read_bytes())
        output.update(data['output_sha256'])
        decoded.update(data['decoded_rgb_sha256'])
    prior.update(output_sha256=output,decoded_rgb_sha256=decoded)
    (folder/'Pairs.json').write_text(json.dumps(prior,indent=2,ensure_ascii=False)+'\n',encoding='utf8')



def overall(initial,folder):
    """One board across both stages without resampling the source frames."""
    import os
    import tempfile
    from SpruceLight import draw_board
    captions={
        'roof':'01    Контур стадиона    /    С высоты',
        'bank':'02    Вираж    /    Покрытие за воротами',
        'track':'03    Бровка    /    Вид в сторону поля',
        'gate':'04    Штрафная    /    Прежняя точка у ворот',
    }
    titles={'Before':'ДО     /     Заросшее поле','After':'ПОСЛЕ     /     Поле и дорожка'}
    common=None
    states={}
    for stage,root in (('Before',initial),('After',folder/'After')):
        m=json.loads((root/'manifest.json').read_bytes())
        config={k:m[k] for k in ('source','origin_m','basis','camera_component','width','samples',
                                'sky','sun','sun_strength','tree_limit_m','seed','ev','color_transform')}
        config['views']={k:m['views'][k] for k in captions}
        if common and config!=common:raise ValueError('different baseline camera or exposure')
        if m['comparison']!=stage or m['stadium']['removed']!=(0 if stage=='Before' else 31):
            raise ValueError('incorrect cleared baseline')
        common=config
        states[stage]=dict(stadium=m['stadium'],triangles=m['triangles'],
                           section_hashes={k:v['sha256'] for k,v in m['meshes'].items()})
    common.update(stages=states,triangles=[v['triangles'] for v in states.values()])
    # The source folders are on the same volume. Temporary links reuse the
    # original JPEG data and leave the two intermediate pairs untouched.
    with tempfile.TemporaryDirectory(dir=folder) as work:
        work=Path(work)
        for stage,root in (('Before',initial),('After',folder/'After')):
            (work/stage).mkdir()
            for key in captions:
                file=f'{stage}_{key}.jpg'
                os.link(root/file,work/stage/file)
        draw_board(work,common,titles,captions,'Футбольное поле','Overall.jpg',
                   'P35M    /    В каждой паре совпадают камеры и свет. Изменены растения, покрытие и рамы ворот.',
                   'Контур OSM от 16.03.2017. Без Nanite и проверки в движке.','BC-сжатия',grouped=True)
        (work/'Overall.jpg').replace(folder/'Overall.jpg')
        (work/'Pairs.json').replace(folder/'OverallPairs.json')


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('meshes',type=Path)
    parser.add_argument('--reference',type=Path)
    parser.add_argument('--initial',type=Path)
    args=parser.parse_args()
    compare(args.folder,args.meshes,args.reference)
    if args.initial:overall(args.initial,args.folder)
