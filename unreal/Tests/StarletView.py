"""№23–24, 28–30, 33–34, 36–45, 48–52, 54–57, 59–60. Внешняя проверка компоновки P35M, P35H и камер в Cycles. Вне UE."""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
import numpy as np
from hero_preview import LAYERS, AXIS
from mathutils import Matrix
from DuoPoseView import Source, studio
from RiverView import render
from preview import op, point


class StationSource:
    """Тот же комплект, что у bMelange в APosadkaKasper."""
    def __init__(self, folder):
        self.folder = folder

    def __truediv__(self, key):
        if key == 'runtime/hero.rig':
            return self.folder/'runtime/kasper_melange.rig'
        if key == 'hero':
            return self
        if key in ('body.png', 'body_n.png'):
            return self.folder/'kasper/melange'/key
        return self.folder/'kasper'/key


def frame(args, t, output, cache=None):
    out = args.out.resolve()

    spot = getattr(args, "spot", None)

    eight = getattr(args, "eight", None)
    brace = getattr(args, "brace", None)
    courtesy = getattr(args, "courtesy", None)
    busstop = getattr(args, "busstop", None)
    summit = getattr(args, "summit", None)
    desk = getattr(args, "desk", None)
    pardon = getattr(args, "pardon", None)
    landing = getattr(args, "landing", None)
    rotor = getattr(args, "rotor", None)
    rocco = getattr(args, "rocco", None)
    roof = getattr(args, "roof", None)
    grace = getattr(args, "grace", None)
    price = getattr(args, "price", None)
    wharf = getattr(args, "wharf", None)
    gift = getattr(args, "gift", None)
    reel = getattr(args, "reel", None)
    halt = getattr(args, "halt", None)
    spool = getattr(args, "spool", None)
    lot = getattr(args, "lot", None)
    silence = getattr(args, "silence", None)
    pier = getattr(args, "pier", None)
    backwater = getattr(args, "backwater", None)
    apron = getattr(args, "apron", None)
    cargo = getattr(args, "cargo", None)
    relay = getattr(args, "relay", None)
    midnight = getattr(args, "midnight", None)
    airlift = getattr(args, "airlift", None)
    left = getattr(args, "left", None)
    meet = getattr(args, "meet", None)
    score = getattr(args, "score", None)
    heir = getattr(args, "heir", None)
    cinema = getattr(args, "cinema", None)
    solo = getattr(args, "solo", None)
    tour = getattr(args, "tour", None)
    suite = getattr(args, "suite", None)
    fund = getattr(args, "fund", None)
    advance = getattr(args, "advance", None)
    booth = getattr(args, "studio", None)
    window = getattr(args, "window", None)
    contract = getattr(args, "contract", None)
    openair = getattr(args, "openair", None)
    spare = getattr(args, "spare", None)
    latch = getattr(args, "latch", None)
    wall = getattr(args, "wall", None)
    letter = getattr(args, "letter", None)
    duet = getattr(args, "duet", None)
    proof = getattr(args, "proof", None)
    appraisal = getattr(args, "appraisal", None)
    market = getattr(args, "market", None)
    warm = getattr(args, "warm", None)

    def get(s):
        if eight:
            return subprocess.check_output([out/'EightExport', args.data, args.utug, out,
                                            str(eight), str(s)], text=True)
        if brace:
            return subprocess.check_output([out/'BraceExport', args.data, args.utug, out,
                                            str(brace), str(s)], text=True)
        if courtesy:
            return subprocess.check_output([out/'CourtesyExport', args.data, args.utug, out,
                                            str(courtesy), str(s)], text=True)
        if busstop:
            return subprocess.check_output([out/'BusStopExport', args.data, args.utug, out,
                                            str(busstop), str(s)], text=True)
        if summit:
            return subprocess.check_output([out/'SummitExport', args.data, args.utug, out,
                                            str(summit), str(s)], text=True)
        if desk:
            return subprocess.check_output([out/'DeskExport', args.data, args.utug, out,
                                            str(desk), str(s)], text=True)
        if pardon:
            return subprocess.check_output([out/'PardonExport', args.data, args.utug, out,
                                            str(pardon), str(s)], text=True)
        if landing:
            return subprocess.check_output([out/'LandingExport', args.data, args.utug, out,
                                            str(landing), str(s)], text=True)
        if rotor:
            return subprocess.check_output([out/'RotorExport', args.data, args.utug, out,
                                            str(rotor), str(s)], text=True)
        if rocco:
            return subprocess.check_output([out/'RoccoExport', args.data, args.utug, out,
                                            str(rocco), str(s)], text=True)
        if roof:
            return subprocess.check_output([out/'RoofExport', args.data, args.utug, out,
                                            str(roof), str(s)], text=True)
        if grace:
            return subprocess.check_output([out/'GraceExport', args.data, args.utug, out,
                                            str(grace), str(s)], text=True)
        if price:
            return subprocess.check_output([out/'PriceExport', args.data, args.utug, out,
                                            str(price), str(s)], text=True)
        if wharf:
            return subprocess.check_output([out/'WharfExport', args.data, args.utug, out,
                                            str(wharf), str(s)], text=True)
        if gift:
            return subprocess.check_output([out/'GiftExport', args.data, args.utug, out,
                                            str(gift), str(s)], text=True)
        if reel:
            return subprocess.check_output([out/'ReelExport', args.data, args.utug, out,
                                            str(reel), str(s)], text=True)
        if halt:
            return subprocess.check_output([out/'HaltExport', args.data, args.utug, out,
                                            str(halt), str(s)], text=True)
        if spool:
            return subprocess.check_output([out/'SpoolExport', args.data, args.utug, out,
                                            str(spool), str(s)], text=True)
        if lot:
            return subprocess.check_output([out/'LotExport', args.data, args.utug, out,
                                            str(lot), str(s)], text=True)

        if silence:
            return subprocess.check_output([out/'SilenceExport', args.data, args.utug, out,
                                            str(silence), str(s)], text=True)

        if pier:
            return subprocess.check_output([out/'PierExport', args.data, args.utug, out,
                                            str(pier), str(s)], text=True)
        if backwater:
            return subprocess.check_output([out/'BackwaterExport', args.data, args.utug, out,
                                            str(backwater), str(s)], text=True)
        if apron:
            return subprocess.check_output([out/'ApronExport', args.data, args.utug, out,
                                            str(apron), str(s)], text=True)
        if cargo:
            return subprocess.check_output([out/'CargoExport', args.data, args.utug, out,
                                            str(cargo), str(s)], text=True)
        if relay:
            return subprocess.check_output([out/'RelayExport', args.data, args.utug, out,
                                            str(relay), str(s)], text=True)
        if midnight:
            return subprocess.check_output([out/'MidnightExport', args.data, args.utug, out,
                                            str(midnight), str(s)], text=True)
        if airlift:
            return subprocess.check_output([out/'AirliftExport', args.data, args.utug, out,
                                            str(airlift), str(s)], text=True)
        if left:
            return subprocess.check_output([out/'LeftExport', args.data, args.utug, out,
                                            str(left), str(s)], text=True)
        if meet:
            return subprocess.check_output([out/'MeetExport', args.data, args.utug, out,
                                            str(meet), str(s)], text=True)
        if score:
            return subprocess.check_output([out/'ScoreExport', args.data, args.utug, out,
                                            str(score), str(s)], text=True)
        if heir:
            return subprocess.check_output([out/'HeirExport', args.data, args.utug, out,
                                            str(heir), str(s)], text=True)
        if cinema:
            return subprocess.check_output([out/'CinemaExport', args.data, args.utug, out,
                                            str(cinema), str(s)], text=True)
        if solo:
            return subprocess.check_output([out/'SoloExport', args.data, args.utug, out,
                                            str(solo), str(s)], text=True)
        if tour:
            return subprocess.check_output([out/'TourExport', args.data, args.utug, out,
                                            str(tour), str(s)], text=True)
        if suite:
            return subprocess.check_output([out/'SuiteExport', args.data, args.utug, out,
                                            str(suite), str(s)], text=True)
        if fund:
            return subprocess.check_output([out/'FundExport', args.data, args.utug, out,
                                            str(fund), str(s)], text=True)
        if advance:
            return subprocess.check_output([out/'AdvanceExport', args.data, args.utug, out,
                                            str(advance), str(s)], text=True)
        if booth:
            return subprocess.check_output([out/'StudioExport', args.data, args.utug, out,
                                            str(booth), str(s)], text=True)
        if window:
            return subprocess.check_output([out/'WindowExport', args.data, args.utug, out,
                                            str(window), str(s)], text=True)
        if contract:
            return subprocess.check_output([out/'ContractExport', args.data, args.utug, out,
                                            str(contract), str(s)], text=True)
        if openair:
            return subprocess.check_output([out/'OpenAirExport', args.data, args.utug, out, str(openair),
                                            str(s), '-'], text=True)
        if spare:
            return subprocess.check_output([out/'SpareExport', args.data, args.utug, out, str(spare), str(s)], text=True)
        if latch:
            return subprocess.check_output([out/'LatchExport', args.data, args.utug, out, str(latch), str(s)], text=True)
        if wall:
            return subprocess.check_output([out/'WallExport', args.data, args.utug, out, str(wall), str(s)], text=True)
        if letter:
            return subprocess.check_output([out/'LetterExport', args.data, args.utug, out, str(letter), str(s)], text=True)
        if duet:
            return subprocess.check_output([out/'DuetExport', args.data, args.utug, out, str(duet),
                                            str(int(args.partner)), str(s), '-'], text=True)
        if proof:
            return subprocess.check_output([out/'ProofExport', args.data, args.utug,
                                            out, str(proof), str(s)], text=True)
        if appraisal:
            return subprocess.check_output([out/'AppraisalExport', args.data, args.utug,
                                            out, str(appraisal), str(s)], text=True)
        if market:
            return subprocess.check_output([out/'MarketExport', args.data, args.utug,
                                            str(int(args.partner)), out, str(market), str(s)], text=True)
        if warm:
            return subprocess.check_output([out/'WarmExport', args.data, args.utug, args.cast or args.data,
                                            out, str(warm), str(s)], text=True)
        if spot:
            return subprocess.check_output([out/'SpotExport', args.data, args.utug, out, str(spot), str(s)], text=True)
        if getattr(args, "home", None):
            return subprocess.check_output([out/'HomeExport', args.data, args.utug, out, str(args.home), str(s)], text=True)
        if getattr(args, "checkout", False):
            return subprocess.check_output([out/'CheckoutExport', args.data, args.utug, out, str(s)], text=True)
        if args.delights:
            return subprocess.check_output([out/'DelightsCast', args.data, args.utug, out, str(args.delights), str(s)], text=True)
        if args.steps:
            command = [out/'StepsCast', args.data, args.utug, out, str(args.steps), str(s)]
            return subprocess.check_output(command + (['--slip'] if args.slip else []), text=True)
        if args.dawn:
            return subprocess.check_output([out/'DawnCast', args.data, args.utug, out, str(args.dawn), str(s)], text=True)
        return subprocess.check_output([out/'StarletCast', args.data, args.utug, out, str(s)], text=True)

    if not eight and not brace and not courtesy and not busstop and not summit and not desk and not pardon and not landing and not rotor and not rocco and not roof and not grace and not price and not wharf and not gift and not reel and not halt and not spool and not lot and not silence and not pier and not backwater and not apron and not cargo and not relay and not midnight and not airlift and not left and not meet and not score and not heir and not cinema and not solo and not tour and not suite and not fund and not advance and not booth and not window and not contract and not openair and not spare and not latch and not wall and not letter and not duet and not proof and not appraisal and not market and not warm and not spot and not getattr(args, "home", None) and not getattr(args, "checkout", False) and not args.delights and not args.dawn and not args.steps and not (out/'satchel.p35').exists():
        get(-1)
    values = list(map(float, get(t).split(',')))
    x, y, z, u, v, w, fov, cut, lobby = values[:9]
    names = 'desk bedroom key satchel openbag statue disk recorder torch slider'.split()
    if getattr(args, "checkout", False):
        names = ['desk', 'frame', 'shutter', 'satchel'] + [f'mask{i}' for i in range(14)]
    if getattr(args, "home", None):
        names = ['home', 'loan', 'own']
    if eight:
        names = [f"eight{i}" for i in range(int((out/"parts57.txt").read_text()))]
    if brace:
        names = [f"brace{i}" for i in range(int((out/"parts56.txt").read_text()))]
    if courtesy:
        names = [f"courtesy{i}" for i in range(int((out/"parts55.txt").read_text()))]
    if busstop:
        names = [f"busstop{i}" for i in range(int((out/"parts54.txt").read_text()))]
    elif summit:
        names = [f"summit_{i}" for i in range(int((out/"parts93.txt").read_text()))]
    elif desk:
        names = [f"desk_{i}" for i in range(int((out/"parts91.txt").read_text()))]
    elif pardon:
        names = [f"pardon_{i}" for i in range(int((out/"parts90.txt").read_text()))]
    elif landing:
        names = [f"landing_{i}" for i in range(int((out/"parts89.txt").read_text()))]
    elif rotor:
        names = [f"rotor_{i}" for i in range(int((out/"parts88.txt").read_text()))]
    elif rocco:
        names = [f"rocco_{i}" for i in range(int((out/"parts87.txt").read_text()))]
    elif roof:
        names = [f"roof_{i}" for i in range(int((out/"parts86.txt").read_text()))]
    elif grace:
        names = [f"grace_{i}" for i in range(int((out/"parts85.txt").read_text()))]
    elif price:
        names = [f"price_{i}" for i in range(int((out/"parts84.txt").read_text()))]
    elif wharf:
        names = [f"wharf_{i}" for i in range(int((out/"parts83.txt").read_text()))]
    elif gift:
        names = [f"gift_{i}" for i in range(int((out/"parts82.txt").read_text()))]
    elif reel:
        names = [f"reel{reel}_{i}" for i in range(int((out/"parts80.txt").read_text()))]
    elif halt:
        names = [f"halt{halt}_{i}" for i in range(int((out/"parts79.txt").read_text()))]
    elif spool:
        names = [f"spool{spool}_{i}" for i in range(int((out/"parts78.txt").read_text()))]
    elif lot:
        names = [f"lot{lot}_{i}" for i in range(int((out/"parts77.txt").read_text()))]

    elif silence:
        names = [f"silence{silence}_{i}" for i in range(int((out/"parts76.txt").read_text()))]

    elif pier:
        names = [f"pier{pier}_{i}" for i in range(int((out/"parts75.txt").read_text()))]
    elif backwater:
        names = [f"backwater{backwater}_{i}" for i in range(int((out/"parts74.txt").read_text()))]
    elif apron:
        names = [f"apron{apron}_{i}" for i in range(int((out/"parts73.txt").read_text()))]
    elif cargo:
        names = [f"cargo{cargo}_{i}" for i in range(int((out/"parts72.txt").read_text()))]
    elif relay:
        names = [f"relay{relay}_{i}" for i in range(int((out/"parts71.txt").read_text()))]
    elif midnight:
        names = [f"midnight{midnight}_{i}" for i in range(int((out/"parts70.txt").read_text()))]
    elif airlift:
        names = [f"airlift{airlift}_{i}" for i in range(int((out/"parts69.txt").read_text()))]
    elif left:
        names = [f"left{i}" for i in range(int((out/"parts68.txt").read_text()))]
    elif score:
        names = [f"score{i}" for i in range(int((out/"parts66.txt").read_text()))]
    elif heir:
        names = [f"heir{i}" for i in range(int((out/"parts65.txt").read_text()))]
    elif cinema:
        names = [f"cinema{i}" for i in range(int((out/"parts64.txt").read_text()))]
    elif solo:
        names = [f"solo{i}" for i in range(int((out/"parts63.txt").read_text()))]
    elif tour:
        names = [f"tour{i}" for i in range(int((out/"parts62.txt").read_text()))]
    elif suite:
        names = [f"suite{i}" for i in range(int((out/"parts60.txt").read_text()))]
    elif fund:
        names = [f"fund{i}" for i in range(8)]
    elif advance:
        names = [f"advance{i}" for i in range(6)]
    elif booth:
        names = [f'studio{i}' for i in range(7)]
    elif window:
        names = [f'window{i}' for i in range(7)]
    if contract:
        names = [f'contract{i}' for i in range(11)]
    if openair:
        names = [f'openair{i}' for i in range(5)]
    if spare:
        names = [f'spare{i}' for i in range(8)] + ['spot_torp']
        names.extend('torp_wheel_'+side for side in ('fl','fr','rl','rr'))
        names.extend(f'torp_brake_{i}' for i in range(4))
    if latch:
        names = [f'latch{i}' for i in range(3)]
    elif wall:
        names = [f'wall{i}' for i in range(8)]
    elif letter:
        names = [f'letter{i}' for i in range(7)]
    elif duet:
        names = [f'duet{i}' for i in range(12)]
    elif proof:
        names = [f'proof{i}' for i in range(14)]
    elif appraisal:
        names = [f'appraisal{i}' for i in range(11)]
    elif market:
        names = [f'market{i}' for i in range(6)]
    elif warm:
        # Frame() emits all PosadkaWarm::Total pieces, including hidden reel props.
        # Missing seven transforms shifts the actors into the lamp data without
        # a reshape error (7 * 6 fields look like six extra lights).
        names = [f'warm{i}' for i in range(15)]
        if len(values) != 9 + 6*len(names) + 3*4 + 9*7:
            raise ValueError("WarmExport layout changed: expected 15 pieces, 3 actors and 9 lights")
    if spot or meet:
        names = ([f"meet{i}" for i in range(int((out/"parts67.txt").read_text()))]
                 if meet else ['dk', 'guest', 'owner'])
        for key in ['torp', 'klassik' if meet or spot == 3 else 'klin']:
            names.append("spot_"+key)
            names.extend(key+'_wheel_'+part for part in ('fl', 'fr', 'rl', 'rr'))
        names.extend(f'{key}_brake_{i}' for key in ('torp', 'klassik' if meet or spot == 3 else 'klin') for i in range(4))
    if args.steps:
        names = ['balcony', 'recorder']
    if args.delights:
        names = 'hall desk packet lera left right'.split()
    end = 9+6*len(names)
    transforms = np.array(values[9:end]).reshape(-1, 6)
    size = 12 if warm else 8
    actors = np.array(values[end:end+size]).reshape(-1, 4)
    lights = np.array(values[end+size:]).reshape(-1, 7)
    monitor = None
    if apron:
        # Ранние экспорты не содержат монитора и матрицы головы.
        head = out/"apron-head.bin"
        key = f"apron{apron}_monitor"
        if (out/(key+".p35")).is_file() and head.is_file() and head.stat().st_mtime_ns >= (out/"hero.bin").stat().st_mtime_ns:
            names.append(key)
            # Кость 4 в метрах. Циклическая перестановка XYZ рига в ZXY Blender.
            raw = np.fromfile(head, '<f4').reshape(3, 4)
            monitor = Matrix(np.vstack((raw[np.ix_([2, 0, 1], [2, 0, 1, 3])], [0, 0, 0, 1])))
    if args.dawn:
        names[0] = f'dawn-pack{args.dawn}'
        indices = [0, 1, 5, 7]
        names = [names[i] for i in indices]
        transforms = transforms[indices]
    if cache is None:
        cache = {}
    if not cache:
        cache["parts"] = render(args.data, None, [
            (args.data/'meshes' if (spot or spare or meet) and '_wheel_' in name else out)/(name+'.p35')
            for name in names],
                                samples=args.samples, threads=args.threads)
        for obj in bpy.context.scene.objects:
            if obj.name == 'Backdrop' or obj.type == 'LIGHT':
                obj.hide_render = True
        bpy.context.scene.world.color = (.07, .09, .145)
    objects = cache["parts"]
    scene = bpy.context.scene
    scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
    scene.camera.location = point((x, y, z))
    scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.view_settings.exposure = 0.
    scene.render.resolution_x = args.width
    scene.render.resolution_y = 2*round(args.width/4.8)
    scene.render.image_settings.quality = 92

    for obj, (show, px, py, pz, yaw, pitch) in zip(objects, transforms):
        obj.location = point((px, py, pz))
        obj.rotation_euler = (0., -math.radians(pitch), -math.radians(yaw))
        obj.hide_render = not show or (getattr(args, "bare", False) and obj not in objects[:2 if score or left or summit or desk or pardon or landing or rotor or rocco or roof or grace or price or wharf or gift or reel or halt or spool or lot or silence or pier or backwater or apron or cargo or relay or midnight or airlift else 1]
                                       and not (meet and obj in objects[-18:]))

    def model(name, folder, base, yaw):
        pose = out/(name+'.bin')
        if name not in cache:
            source = StationSource(folder) if name == 'kasper' else Source(folder, name)
            studio.actor(source, pose, name)
            cache[name] = True
        else:
            with pose.open('rb') as src:
                if src.read(4) != b'WALK':
                    raise ValueError('Expected WALK')
                for layer in LAYERS[:-1]:
                    mesh = scene.objects[name+'_'+layer].data
                    data = np.fromfile(src, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
                    mesh.vertices.foreach_set('co', (data[:, :3]*AXIS*.01).ravel())
                    mesh.normals_split_custom_set_from_vertices(data[:, 3:]*AXIS)
                    mesh.update()
        shift = Matrix.Translation(point(base)) @ Matrix.Rotation(math.radians(-yaw), 4, 'Z')
        for item in scene.objects:
            if item.name.startswith(name+'_'):
                item.hide_render = False
                item.matrix_world = shift

    for item in scene.objects:
        if item.name.startswith('hero_'):
            item.hide_render = bool(lobby)
    if not lobby:
        model('hero', args.data, actors[0, :3], actors[0, 3])
    if monitor is not None:
        base, yaw = actors[0, :3], actors[0, 3]
        objects[-1].matrix_world = Matrix.Translation(point(base)) @ Matrix.Rotation(math.radians(-yaw), 4, 'Z') @ monitor
        objects[-1].hide_render = bool(lobby or getattr(args, "bare", False))
    if ((desk or pardon) and not lobby) or (rotor and t < 9.):
        for item in scene.objects:
            if item.name.startswith('utug_'):
                item.hide_render = True
    elif not left and not apron:
        model('utug', args.utug, actors[1, :3], actors[1, 3])
    if warm:
        model('kasper', args.cast or args.data, actors[2, :3], actors[2, 3])
    for i, light in enumerate(lights):
        xyz, color, flux = light[:3], light[3:6], light[6]
        if i not in cache:
            cache[i] = bpy.data.lights.new(f'practical-{i}', 'POINT')
            op(cache[i].name, cache[i]).location = point(xyz)
        lamp = cache[i]
        if duet or suite or tour or solo or cinema or heir or score or meet or left or summit or desk or pardon or landing or rotor or rocco or roof or grace or price or wharf or gift or reel or halt or spool or lot or silence or pier or backwater or apron or cargo or relay or midnight or airlift:
            scene.objects[lamp.name].location = point(xyz)
        lamp.energy, lamp.color, lamp.shadow_soft_size = flux/9., color, .07

    scene.render.filepath = str(output.resolve())
    if getattr(args, "no_denoise", False):
        scene.cycles.use_denoising = False
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('utug', type=Path)
    mode = cli.add_mutually_exclusive_group()
    cli.add_argument('--partner', action='store_true')
    cli.add_argument('--cast', type=Path)
    mode.add_argument('--eight', type=int, choices=range(1, 5))
    mode.add_argument('--brace', type=int, choices=range(1, 5))
    mode.add_argument('--courtesy', type=int, choices=range(1, 5))
    mode.add_argument('--busstop', type=int, choices=range(1, 6))
    mode.add_argument('--desk', type=int, choices=range(1, 25))
    mode.add_argument('--pardon', type=int, choices=range(1, 33))
    mode.add_argument('--landing', type=int, choices=range(1, 36))
    mode.add_argument('--summit', type=int, choices=(1, 2, 3, 4, 5, 6))
    mode.add_argument('--rotor', type=int, choices=range(1, 13))
    mode.add_argument('--rocco', type=int, choices=range(1, 31))
    mode.add_argument('--roof', type=int, choices=range(1, 21))
    mode.add_argument('--grace', type=int, choices=range(1, 17))
    mode.add_argument('--price', type=int, choices=range(1, 13))
    mode.add_argument('--wharf', type=int, choices=range(1, 13))
    mode.add_argument('--gift', type=int, choices=range(1, 11))
    mode.add_argument('--reel', type=int, choices=range(1, 13))
    mode.add_argument('--halt', type=int, choices=range(1, 7))
    mode.add_argument('--spool', type=int, choices=range(1, 7))
    mode.add_argument('--lot', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--silence', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--pier', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--backwater', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--apron', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--cargo', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--relay', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--midnight', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--airlift', type=int, choices=(1, 2, 3, 4))
    mode.add_argument('--left', type=int, choices=(1, 2, 3, 4, 5))
    mode.add_argument('--meet', type=int, choices=(1, 2, 3))
    mode.add_argument('--score', type=int, choices=(1, 2))
    mode.add_argument('--heir', type=int, choices=(1, 2, 3))
    mode.add_argument('--cinema', type=int, choices=(1, 2, 3))
    mode.add_argument('--solo', type=int, choices=(1, 2, 3))
    mode.add_argument('--tour', type=int, choices=(1, 2, 3))
    mode.add_argument('--suite', type=int, choices=(1, 2))
    mode.add_argument('--fund', type=int, choices=range(1, 4))
    mode.add_argument('--advance', type=int, choices=range(1, 4))
    mode.add_argument('--studio', type=int, choices=range(1, 4))
    mode.add_argument('--window', type=int, choices=range(1, 4))
    mode.add_argument('--contract', type=int, choices=range(1, 4))
    mode.add_argument('--openair', type=int, choices=range(1, 4))
    mode.add_argument('--spare', type=int, choices=range(1, 5))
    mode.add_argument('--latch', type=int, choices=range(1, 5))
    mode.add_argument('--wall', type=int, choices=(1, 2))
    mode.add_argument('--letter', type=int, choices=range(1, 5))
    mode.add_argument('--duet', type=int, choices=range(1, 7))
    mode.add_argument('--proof', type=int, choices=[1, 2, 3, 4])
    mode.add_argument('--appraisal', type=int, choices=[1, 2, 3, 4])
    mode.add_argument('--market', type=int, choices=[1, 2, 3])
    mode.add_argument('--warm', type=int, choices=[1, 2, 3])
    mode.add_argument('--spot', type=int, choices=[1, 2, 3])
    mode.add_argument('--home', type=int, choices=[1, 2, 3])
    mode.add_argument('--checkout', action='store_true')
    mode.add_argument('--delights', type=int, choices=[1, 2, 3])
    mode.add_argument('--steps', type=int, choices=[1, 2, 3])
    mode.add_argument('--dawn', type=int, choices=[1, 2, 3, 4])
    cli.add_argument('--samples', type=int, default=6)
    cli.add_argument('--no-denoise', action='store_true', help='Cycles without OpenImageDenoise')
    cli.add_argument('--threads', type=int, default=5)
    cli.add_argument('--width', type=int, default=576)
    cli.add_argument('--times', nargs='+', type=float,
                     default=[.5, 1.9, 2.63, 3.72, 4.9, 6.53, 8.9, 9.69, 10.5, 11.2, 11.8, 13., 13.6, 15.55, 17.6])
    cli.add_argument('--slip', action='store_true', help='Срыв в №29, только отдельные кадры')
    cli.add_argument('--bare', action='store_true', help='Оставить только аппаратную и стол №68, площадку и машины №67, помещение и стол №66, основу №65 или помещение №64 или основу двора №33')
    cli.add_argument('--sequence', action='store_true')
    cli.add_argument('--span', type=int, nargs=2, default=None)
    a = cli.parse_args()
    if a.appraisal == 4 and a.sequence:
        cli.error('Момент помощи в №39 доступен для отдельных кадров')
    if a.slip and (not a.steps or a.sequence or max(a.times) > 9.):
        cli.error('--slip requires --steps and --times up to 9 s')
    if a.bare and (not (a.gift or a.reel or a.halt or a.spool or a.lot or a.silence or a.pier or a.backwater or a.apron or a.cargo or a.relay or a.midnight or a.airlift or a.left or a.meet or a.score or a.heir or a.cinema or a.checkout) or a.sequence):
        cli.error('--bare requires --checkout or --cinema or --heir or --score or --meet or --left or --airlift or --gift or --reel or --halt or --spool or --lot or --silence or --pier or --backwater or --apron or --cargo or --relay or --midnight and explicit times')
    cache = {}
    if a.sequence:
        (a.out/'frames').mkdir(exist_ok=True)
        for i in range(*(a.span or (0, 178 if a.gift else 228 if a.eight else 192 if a.brace else 180 if a.courtesy or a.busstop else 180 if a.apron else 148 if a.spool else 156 if a.lot else 152 if a.silence else 140 if a.pier else 168 if a.backwater else 188 if a.cargo or a.relay else 208 if a.midnight else 152 if a.airlift else 144 if a.left else 168 if a.meet else 208 if a.score else 144 if a.heir else 152 if a.cinema else 168 if a.solo else 208 if a.tour else 196 if a.suite else 198 if a.fund else 222 if a.advance else 276 if a.studio else 240 if a.window else 246 if a.contract else 216 if a.openair else 228 if a.spare else 168 if a.latch else 240 if a.wall else 204 if a.letter else 168 if a.duet else 192 if a.proof else 168 if a.appraisal else 192 if a.market else 144 if a.warm else 132 if a.spot else 132 if a.home == 3 else 114 if a.home else 162 if a.delights else 72 if a.checkout else 186 if a.steps else 150 if a.dawn else 228))):
            t = i/(4 if a.gift or a.reel or a.halt or a.spool or a.lot or a.silence or a.pier or a.backwater or a.apron or a.cargo or a.relay or a.midnight or a.airlift or a.left or a.meet or a.score or a.heir or a.cinema or a.solo or a.tour or a.suite else 6 if a.eight or a.brace or a.courtesy or a.busstop or a.fund or a.advance or a.studio or a.window or a.contract or a.openair or a.spare or a.latch or a.wall or a.letter or a.duet or a.proof or a.appraisal or a.market or a.warm or a.spot or a.home or a.checkout or a.delights or a.steps or a.dawn else 12)
            frame(a, t, a.out/'frames'/f'{i:04d}.jpg', cache)
    else:
        for time in a.times:
            prefix = 'base' if a.bare else 't'
            frame(a, time, a.out/f'{prefix}{time:.2f}.jpg', cache)
