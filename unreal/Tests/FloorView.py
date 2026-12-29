"""Under-floor diagnostic for the front left 2114. Fixed rig immediately
after the side blow, no time step between StrikeAt and the render snapshot.
Run from unreal/ with the same inputs as BandView.py:
  python3 Tests/FloorView.py export <out> <flex> <CordCut>  (DXC and Vulkan)
  python3 Tests/FloorView.py render <out> <wheels> <brakes>  (bpy 4.3)
  python3 Tests/FloorView.py sheet <out>  (Pillow)

Both tests run the same C++ binary, with and without a confirmed road plane
in StrikeAt. For the illustration both tyres are displayed under load.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from BandView import STATES

RIG = r"""
static void Trial(const char* File,bool Supported)
{
    constexpr int Id=PosadkaLineup::Torp;
    constexpr double Floor=.224428;
    APosadkaCar Car;
    Setup(Car,Id,0);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    BeadTest::Rig Stock(Id,-1,0,BeadTest::Impact::Stock);
    auto& D=Car.Drive;
    D=Stock.D;
    D.Vx=0.;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    T.Pierce(0);
    for (int I=0;I<480;++I) T.Leak(1./120.,0.);
    const double W=.01*Stock.Arch.Wheel[0].Width;
    const auto Hit=PosadkaDamage::Point{0.,-W,-.25};
    const bool Broke=Supported ?
        PosadkaDamage::Wheelhouse::StrikeAt(D,0,{},Hit,{0.,1.,0.},W,16.,.04,0.,0.,.01,{},{{0.,0.,1.},Floor}) :
        PosadkaDamage::Wheelhouse::StrikeAt(D,0,{},Hit,{0.,1.,0.},W,16.,.04,0.,0.,.01);
    const double Expected=Supported ? 0. : 1.;
    if (Broke==Supported || T.Carcass[0].Tear!=Expected || T.Carcass[0].Fatigue!=Expected || T.Air[0]!=0. ||
        std::abs(T.Collapse(0)-.215)>1.e-10 || T.Mask!=1u) throw std::runtime_error("unexpected damage");
    // Keep the mesh's nominal 28.48 cm outer radius distinct from the drive radius.
    if (std::abs((28.48-PosadkaTyres::MaterialDrop(T,0))*T.RimScale-100.*Floor)>1.e-5)
        throw std::runtime_error("unsupported profile");
    Car.ContactPatch[0]=true;
    Car.SupportDrop[0]=0.;
    Car.RimFloor[0]=FPlane({},FVector::UpVector);
    UProceduralMeshComponent Surface;
    Car.TornWheel[0]=&Surface;
    Car.TornState[0].bStamped=Car.TornState[0].bHeel=true;
    Poses.open(File);
    Poses<<std::setprecision(16)<<"tick,air,tear,site,drop,flange,shift,angle,arc,scale,width,ux,uy,uz,"
        "fx,fy,fz,height,c20,c21,c22,c23,weight,rebound\n";
    WheelPose(Car,{0.,0.,100.*Floor},0);
    Poses.close();
    std::cout<<File<<" half-width cm "<<W*100.<<" radius m "<<D.Spec.WheelRadius<<" fatigue "
             <<T.Carcass[0].Fatigue<<" tear "<<T.Carcass[0].Tear<<'\n';
}

int main(int Count,char** Args)
{
    if (Count!=3) return 2;
    Poses.exceptions(std::ios::badbit|std::ios::failbit);
    Trial(Args[1],false);
    Trial(Args[2],true);
}
"""


def export(out, flex, cutter):
    import LandingActor
    from LandingTrace import SOURCE, load
    from TyreDispatch import compile_contact, dispatch
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp)/'FloorView.cpp'
        exe = src.with_suffix('.exe')
        src.write_text(LandingActor.source().split('static void Landing(')[0]+RIG, encoding='utf-8')
        subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++20', '-O2', '-Wall', '-Wextra', '-Wshadow',
                        '-Werror', '-pedantic', '-ITests', '-ISource/Posadka35', '-ISource/PosadkaBake/Private',
                        str(src), '-o', str(exe)], check=True)
        subprocess.run([exe, *(out/(state+'.csv') for state in STATES)], check=True)
    name = 'stock_samara_tyre_l'
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(os.environ.get('DXC', 'dxc'), SOURCE), 65536)
        for state in STATES:
            with (out/(state+'.csv')).open() as file:
                row, = csv.DictReader(file)
            r = {k: float(v) for k, v in row.items()}
            directory = flex
            if r['tear']:
                directory = out/'cut'
                subprocess.run([cutter, flex, directory, row['site'], row['tear'], name, '--heel'], check=True)
            v, f = load(directory, 3, -1)
            tags = np.frombuffer((directory/(name+'.p35')).read_bytes(), np.uint8, len(v)*36, offset=24)[35::36]
            plane = [r[k] for k in ('c20', 'c21', 'c22', 'c23')]
            up = np.array([r[k] for k in ('ux', 'uy', 'uz')])
            if not np.allclose(up, [0., 0., 1.]) or not np.isclose(r['height'], 22.4428):
                raise ValueError('invalid stand orientation')
            if r['tear'] and (not np.allclose(plane, [*up, r['height']]) or not r['weight']):
                raise ValueError('missing contact patch')
            # Uncut rubber still uses TYRE_CONTACT with the pressure drop.
            # CPD26 is enabled by the reinforced heel on the torn mesh only.
            cpd = [r['drop'], r['tear'], r['site'], -1., r['flange'], r['shift'], r['angle'], r['arc'],
                   *([0.]*12), *plane, r['weight'], 0., float(r['tear']>0.), r['rebound']]
            scale = np.array([r['scale'], r['width'], r['scale']])
            xyz = shader(v, cpd, up)*scale+[0., 0., r['height']]
            low = xyz[f, 2].min()*10.
            print(state, 'lowest mm', low, 'gap to rail mm', low+15.572)
            if not np.isfinite(xyz).all() or abs(low) > .01:
                raise ValueError('invalid or overlapping geometry')
            if r['tear']:
                cord = xyz[tags == 250]
                print('cord bounds (cm)', cord.min(axis=0), cord.max(axis=0))
            np.savez_compressed(out/(state+'.npz'), xyz=xyz, faces=f, tags=tags, scale=scale, height=r['height'])


def render(out, wheels, brakes, *, macro_focus=None,
           overview=((0., .079, .016), (0., .45, 0.), .270)):
    import bpy
    from mathutils import Vector
    from ArchView import finish, build, normal, sections
    print("Blender", bpy.app.version_string, "Cycles outside UE")
    if macro_focus is None:
        cut = np.load(out/'before.npz')
        cord = cut['xyz'][cut['tags'] == 250]
        macro_focus = np.median(cord, axis=0)*[.01, -.01, .01]
    target, offset, span_m = overview
    for state, wide in [(s, w) for w in (False, True) for s in STATES]:
        focus = Vector(target if wide else macro_focus)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = 'CYCLES'
        scene.render.threads_mode = 'FIXED'
        scene.render.threads = 2
        scene.cycles.samples = 12
        scene.cycles.seed = 35
        scene.cycles.use_denoising = True
        scene.cycles.max_bounces = 4
        scene.render.resolution_percentage = 100
        scene.render.resolution_x, scene.render.resolution_y = 800, 420
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Medium High Contrast'
        scene.world = bpy.data.worlds.new('Studio')
        scene.world.color = (.13, .15, .18)
        data = np.load(out/(state+'.npz'))
        if wide:
            origin = np.array([0.,0.,data['height']])
            rot, scale = np.eye(3), data['scale']
            metal = finish('Pressed steel',(.29,.305,.32),.34,.82,410.)
            hardware = finish('Fasteners',(.18,.18,.19),.24,.79)
            for i,(v,f,n) in enumerate(sections(wheels/'stock_samara_rim2_l.p35')):
                build('R13',(v*scale)@rot+origin,f,[hardware if i==2 else metal],normals=normal(n,scale,rot))
            for v,f,n in sections(brakes/'torp_brake_0.p35'):
                build('Brake',v*scale+origin,f,[finish('Rotor',(.096,.084,.073),.51,.78)],normals=n)
        tyre = finish('Rubber', (.021, .022, .024), .57, 0., 1200.)
        lip = finish('Torn edge', (.042, .041, .039), .8)
        cord_mat = finish('Threads', (.27, .21, .16), .69)
        tag = data['tags'][data['faces']].min(axis=1)
        ids = (tag == 251).astype(int)+2*(tag == 250)
        build('2114', data['xyz'], data['faces'], [tyre, lip, cord_mat], ids)
        camera = bpy.data.cameras.new('Outer sidewall')
        eye = bpy.data.objects.new('Outer sidewall', camera)
        scene.collection.objects.link(eye)
        scene.camera = eye
        camera.type, camera.ortho_scale = 'ORTHO', span_m if wide else .032
        camera.clip_start = .001
        eye.location = focus + Vector(offset if wide else (-.018, .16, -.14))
        eye.rotation_euler = (focus-eye.location).to_track_quat('-Z', 'Y').to_euler()
        for xyz, power, span, color in (((-.23, .06, -.12), 6., .13, (.7, .82, 1.)),
                                        ((.18, .09, .145), 5., .12, (1., .85, .65)),
                                        ((.11, .07, -.225), 4., .13, (.90, .94, 1.))):
            block = bpy.data.lights.new('Softbox', 'AREA')
            block.energy, block.size, block.color = (.16 if wide else .45)*power, span, color
            lamp = bpy.data.objects.new('Softbox', block)
            scene.collection.objects.link(lamp)
            lamp.location = focus+Vector(xyz)
            lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = str((out/(('side_' if wide else 'macro_')+state+'.png')).resolve())
        bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    bg, ink, dim, mint, amber = '#101920', '#f0f5f6', '#abc1cb', '#7ee5c3', '#ffbc78'
    plate = Image.new('RGB', (1664, 1200), bg)
    draw = ImageDraw.Draw(plate)

    def label(x, y, text, size=22, color=ink, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), text, fill=color, font=font, anchor=anchor)

    label(24, 43, 'ВАЗ-2114    /    Кромка ниже опоры', 41, bold=True)
    label(1640, 44, 'R13     /     ПЕРЕДНЕЕ ЛЕВОЕ', 24, dim, True, 'rm')
    label(24, 104, 'Стенд    ·    4 с после прокола    ·    Давление 0 %    ·    Скорость кромки 16 м/с    ·    Сразу после расчёта', 25, dim)
    draw.line((24, 145, 1640, 145), '#40505d', 2)
    label(24, 185, 'Без учёта опоры    /    Ложный разрыв', 30, amber, True)
    label(840, 185, 'С учётом опоры    /    Удар исключён', 30, mint, True)
    for i, state in enumerate(STATES):
        x = 24+816*i
        for stem, y in [('side_', 219), ('macro_', 704)]:
            with Image.open(out/(stem+state+'.png')) as src:
                if src.size != (800, 420):
                    raise ValueError('overlay requires 800 × 420')
                plate.paste(src.convert('RGB'), (x, y))
        # Side view is orthographic. The line and rail are dimension annotations.
        p = 800./270.
        zero = 219+210+16.*p
        edge = round(zero+15.572*p)
        for left in range(x, x+800, 20):
            draw.line((left, round(zero), left+13, round(zero)), mint, 2)
        draw.rectangle((x+400-round(40*p), edge, x+400+round(40*p), round(zero+35.572*p)), '#513a26', amber, 2)
        label(x+400, edge+29, '80 × 20 мм', 22, amber, True, 'mm')
        draw.line((x+548, round(zero), x+548, edge), ink, 2)
        for y in [round(zero), edge]:
            draw.line((x+541, y, x+555, y), ink, 2)
        label(x+568, edge-23, '15,572 мм', 22, ink, True)
        label(x+18, edge-23, 'Плоскость опоры', 21, mint, True)
    label(24, 671, 'Вид снизу    /    Ширина кадра 32 мм', 24, bold=True)
    label(1640, 671, 'Сверху показана проекция стендовой полосы под опорой', 22, dim, anchor='rm')
    draw.line((24, 1145, 1640, 1145), '#40505d', 2)
    label(24, 1175, 'Blender 4.3 Cycles    /    Вне UE', 23, mint, True)
    label(1640, 1175, 'Сетка P35M    ·    C++ и TYRE_CONTACT    ·    Одинаковые камера и свет в каждой паре', 22, dim, anchor='rm')
    plate.save(out/'FloorView.jpg', quality=95, subsampling=0)
    plate.resize((998, 720), Image.Resampling.LANCZOS).save(out/'preview.jpg', quality=93)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest='mode', required=True)
    for mode, args in [('export', ['out', 'flex', 'cutter']), ('render', ['out', 'wheels', 'brakes']),
                       ('sheet', ['out'])]:
        cli = modes.add_parser(mode)
        for key in args:
            cli.add_argument(key, type=Path)
    values = vars(parser.parse_args())
    {'export': export, 'render': render, 'sheet': sheet}[values.pop('mode')](**values)
