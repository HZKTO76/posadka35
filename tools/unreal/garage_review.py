"""Проверка ракурсов C++ на запечённых панелях P35M. Blender 4.3+, Cycles CPU.

Из корня проекта после сборки одноимённых тестов из unreal/Tests:
    ./Coachwork unreal/Content/PosadkaData out/panels
    ./FactoryBrake unreal/Content/PosadkaData out/brakes
    ./WheelTrim unreal/Content/PosadkaData out/wheels
    ./BayDetails unreal/Content/PosadkaData/meshes/garage.p35 out/garage.p35
    node tools/test/unreal-style.mjs ./WheelPath unreal/Content/PosadkaData --trace >out/views.txt
    blender -b --factory-startup --python-exit-code 1 -P tools/unreal/garage_review.py -- \
        --garage out/garage.p35 --panels out/panels --trace out/views.txt --model 0 --out out/frames

Можно запускать Python с модулем bpy, без разделителя --. В каждой строке трассы
время в секундах, глаз XYZ и цель XYZ в местных сантиметрах машины, горизонтальный
угол в градусах. У трассы Ride.cpp дополнительно 18 значений посадки, в том
числе выворот и развал каждого колеса. Выходные PNG нумеруются с нуля в порядке входных строк.
Камера использует ракурс из игры, материалы и экспозиция приблизительны.
Для штатных моделей 1–6 добавьте --brakes out/brakes --wheels out/wheels.
У модели 0 ступицы входят в исходную сборку. Для другой сборки колёс
задайте --wheels с каталогом, в котором есть все
четыре файла <wheel.model>.p35 в локальных координатах ступицы.

Перекраска заводских дисков для моделей 1–6:
    ./WheelTrim unreal/Content/PosadkaData out/wheels --stock-only
    ... --model 5 --wheels out/wheels --brakes out/brakes --rim-paint rims.json
При --rim-paint вместо сборок используются раздельные stock_*.p35. В rims.json
запишите RGB (шесть цифр sRGB в hex или целый Tint), металлик, гладкость и лак
в процентах. -1 сохраняет заводской цвет или всю тройку параметров эмали.
    {"rimFace":["d0202a",75,68,100], "rimLip":["c9ccd2",100,96,100],
     "rimFace.rear":[-1,-1,-1,-1], "rimLip.rear":[16711680,45,78,100]}
"""
import argparse
import json
import math
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
UNREAL = HERE.parents[1] / "unreal"


def shots(path):
    frames = []
    for i, line in enumerate(path.read_text(encoding="utf-8-sig").splitlines(), 1):
        if not line.strip():
            continue
        try:
            values = list(map(float, line.split()))
            if len(values) not in (8, 26):
                raise ValueError
            t, x, y, z, a, b, c, fov = values[:8]
            if not all(map(math.isfinite, values)) or not 0 < fov < 180 or (x, y, z) == (a, b, c):
                raise ValueError
        except ValueError as error:
            raise ValueError(f"{path}, строка {i} — неверный ракурс C++") from error
        frames.append((t, (x, y, z), (a, b, c), fov, values[8:]))
    if not frames:
        raise ValueError(f"Пустая трасса {path}")
    return frames


def fixtures():
    # Порядок полей совпадает с PosadkaBay::Lamp. Изменение структуры
    # должно прервать проверку, чтобы случайно не получить тёмный кадр.
    header = UNREAL / "Source/Posadka35/PosadkaBayLight.h"
    source = re.sub(r"//[^\n]*", "", header.read_text(encoding="utf-8"))
    array = re.search(r"Fixtures\s*\[\]\s*=\s*\{(.*?)\}\s*;", source, re.S)
    if not array:
        raise ValueError(f"Не найден массив Fixtures в {header}")
    for spec in re.findall(r"\{([^{}]+)\}", array[1]):
        *numbers, shadow = [s.strip() for s in spec.split(",")]
        if len(numbers) != 13 or shadow not in ("true", "false"):
            raise ValueError(f"Изменился формат светильника в {header}")
        data = [float(s.removesuffix("f")) for s in numbers]
        yield data[:3], data[3:6], *data[6:10], data[10:], shadow == "true"


def tuning_paths(recipe, source):
    """Четыре ступицы из FleetWheels. Вылет комплекта уже входит в позу Ride."""
    result, offsets = [], []
    for i, line in enumerate(recipe.read_text(encoding="utf-8-sig").splitlines()):
        shift, *names = line.split()
        side = "r" if i % 2 else "l"
        if len(names) != 4 or not math.isfinite(float(shift)) or abs(float(shift)) > 20:
            raise ValueError(f"{recipe}, строка {i+1} — неверное крепление")
        for kind, name in zip(("rims", "tyre", "disc", "caliper"), names):
            if not re.fullmatch(rf"mod_{kind}_[a-z0-9_]+_{side}", name):
                raise ValueError(f"{recipe}, строка {i+1} — неверная деталь {name}")
        result.append([source / "meshes" / (name + ".p35") for name in names])
        offsets.append(float(shift))
    if len(result) != 4:
        raise ValueError(f"{recipe} — нужны четыре ступицы")
    return result, offsets


def render(args):
    frames = shots(args.trace)
    lamps = list(fixtures())
    if not lamps:
        raise ValueError("В гараже нет светильников")
    source = args.source.resolve()
    world = json.loads((source / "runtime/world.json").read_text(encoding="utf-8"))
    # Coachwork оставляет панели под именем исходной модели. Комплект
    # механики, краска и центры колёс берутся из общей таблицы Unreal.
    car = world["vehicles"][args.model]
    body = car["body"]
    version = args.panels / "lineup.json"
    scale, width_scale, tint, compact = 1., 1., -1, False
    niva = expedition = False
    cover = tyre = ""
    steering = None
    gauges = []
    if version.exists():
        info = json.loads(version.read_text())
        if info["source"] != args.model:
            raise ValueError("Вариант кузова не совпал с --model")
        args.model = info["base"]
        car = world["vehicles"][args.model]
        scale, tint = info["scale"], info["rgb"]
        width_scale, compact = info.get("widthScale", 1.), info.get("compact", False)
        cover = info.get("cover", "")
        tyre = info.get("tyre", "")
        steering = info.get("steeringOffset")
        gauges = info.get("gauges", [])
        niva, expedition = info.get("niva", False), info.get("expedition", False)
        for wheel, position in zip(car["wheels"], info["hubs"]):
            wheel["position"] = position
    if args.garage.suffix != ".p35" or len(car["wheels"]) != 4:
        raise ValueError("Проверьте файл гаража .p35 и комплектацию машины")
    panels = [args.panels.resolve() / f"{body}_{i}.p35" for i in range(15)]
    wheel_dir = args.wheels.resolve() if args.wheels else source / "meshes"
    factory = (compact or niva or cover or args.rim_paint) and not args.wheel_build
    if args.wheel_build:
        if not (compact or cover in ("samara", "lanos", "tico")) or args.wheels or args.brakes or args.rim_paint or not all(f[-1] for f in frames):
            raise ValueError("--wheel-build требует Matiz, «Самару», 2110, 2111, 2112, 1118, 2170, Tico или Lanos с трассой посадки без штатных колёс и тормозов")
        wheels, brake_offsets = tuning_paths(args.wheel_build, source)
    elif factory:
        if not args.model or (car.get("localOverride") and not (compact or niva or cover)):
            raise ValueError("--rim-paint доступен для штатных моделей 1–6")
        sys.path.insert(0, str(HERE))
        try:
            import garage_rims
        finally:
            sys.path.pop(0)
        mixes = garage_rims.read_mix(args.rim_paint) if args.rim_paint else [(-1,)*4]*4
        if niva or cover == "samara":
            tone = 0xb7bbbc if cover == "samara" else 0xcc7625 if expedition else 0xe2e2d9
            mixes = [(tone if rgb < 0 else rgb, *finish) for rgb, *finish in mixes]
        wheels = garage_rims.stock_paths(wheel_dir, car["wheels"], args.model == 1, compact, niva, expedition, cover, tyre)
    else:
        wheels = [[wheel_dir / (wheel["model"] + ".p35")] for wheel in car["wheels"]]
        if len({wheel[0] for wheel in wheels}) != 4:
            raise ValueError(f"Машине {body} нужны четыре разных файла колёс")
    brakes = ([args.brakes.resolve() / f"{car['body']}_brake_{k}.p35" for k in range(4)]
              if args.brakes and args.model and not car.get("localOverride") else [])
    for part in [args.garage, *panels, *(path for group in wheels for path in group), *brakes]:
        if not part.is_file():
            raise FileNotFoundError(part)

    # При запуске с -P Blender не всегда включает каталог скрипта в sys.path.
    sys.path.insert(0, str(HERE))
    try:
        from preview import bpy, Matrix, Reader, Suspension, Bonnet, customise, op, point
        from garage_materials import decorate, laminate
    finally:
        sys.path.pop(0)
    if not bpy.app.background:
        raise RuntimeError("Для проверки требуется фоновый режим Blender -b")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new("Тон отражений")
    scene.world.color = (.024, .032, .05)
    center, yaw = point(world["garageCar"]), -math.radians(world["garageYaw"])
    orient = Matrix.Rotation(yaw, 3, "Z")

    # Отдельные кэши материалов. Пыль и потёртости мастерской не попадают на машину.
    room = Reader(source)
    room.place(str(args.garage.resolve().with_suffix("")), (0, 0, 0))
    decorate(room, UNREAL / "Content/Python/Workshop")
    # Иначе Blender добавляет .001 к совпадающим именам MI машины.
    for mid, material in room.materials.items():
        material.name = f"MI_Garage_{mid}"
    # Меняем только экземпляры в памяти Cycles. Для открытого капота
    # нужна разборная модель с отдельным моторным отсеком из экспорта.
    vehicle = Reader(source)
    if args.paint is not None:
        colors = next(m['options'] for m in car['custom']['menu'] if m['id'] == 'color')
        if not 0 <= args.paint < len(colors):
            raise ValueError("Нет выбранной эмали")
        tint = int(colors[args.paint]['color'], 16)
    if args.bonnet:
        if any(f[-1] for f in frames):
            raise ValueError("Для капота нужна трасса без поправок подвески")
        hood = Bonnet()
        customise(vehicle, car, center, orient, yaw, f"color={args.paint or 0}", hood=hood)
        if hood.lid is None or hood.bay is None:
            raise ValueError("Нет раздельного капота и двигателя")
        hood.apply(64, center, orient)
        hood.select(64, hood.installed)
        panels, wheels = [], []
    if tint >= 0 and not args.bonnet:
        def linear(c):
            return c / 12.92 if c <= .04045 else ((c + .055) / 1.055)**2.4
        for row in vehicle.rows:
            if row["type"] == "Paint":
                row["paintColor"] = [linear(((tint >> shift) & 255)/255) for shift in (16, 8, 0)]
    ride = Suspension()
    for path in panels:
        obj = vehicle.place(str(path.with_suffix("")), center, yaw)
        obj.name = path.stem
        ride.body.append(obj)
    if steering is not None:
        # Как в PosadkaMode, обод относится к отдельной колонке, не к панели 0.
        wheel = args.panels.resolve() / "samara_steering" if gauges else source / "meshes" / "saray_steering"
        obj = vehicle.place(str(wheel), center, yaw)
        obj.data.transform(Matrix.Translation(point(steering)))
        ride.body.append(obj)
        for x, y, z, angle, ratio in gauges:
            # При смене знака Y в Blender меняется и знак поворота стрелки.
            part = vehicle.place(str(args.panels.resolve() / "samara_pointer"), center, yaw)
            part.data = part.data.copy()
            part.data.transform(Matrix.Translation(point((x, y, z))) @ Matrix.Rotation(angle, 4, 'X')
                                @ Matrix.Diagonal((1., 1., ratio, 1.)))
            ride.body.append(part)
    if args.stickers:
        import garage_stickers
        garage_stickers.attach(vehicle, ride.body, args.stickers)
    if factory:
        paints = garage_rims.materials(vehicle, mixes, args.model == 1 or compact or bool(cover))
    for i, (assembly, wheel) in enumerate(zip(wheels, car["wheels"])):
        hub = center + orient @ point(wheel["position"])
        for j, path in enumerate(assembly):
            obj = vehicle.place(str(path.with_suffix("")), hub, yaw)
            obj.scale = (scale, width_scale, scale)
            obj.name = path.stem
            offset = brake_offsets[i] * width_scale if args.wheel_build and j >= 2 else 0.
            ride.wheels.append((obj, i, point(wheel["position"]), point((0, offset, 0))))
            if factory:
                garage_rims.fit(obj, vehicle, i//2, paints, tyre=j == 1)
    for i, (path, wheel) in enumerate(zip(brakes, car["wheels"])):
        obj = vehicle.place(str(path.with_suffix("")), center + orient @ point(wheel["position"]), yaw)
        obj.name = path.stem
        obj.scale = (scale, width_scale, scale)
        ride.wheels.append((obj, i, point(wheel["position"]), point((0, 0, 0))))
    if 2 in vehicle.materials and vehicle.rows[2]["type"] == "Glass":
        laminate(vehicle.materials[2], vehicle.rows[2]["opacity"])

    def aim(obj, eye, target):
        obj.location = center + orient @ point(eye)
        obj.rotation_euler = (orient @ (point(target) - point(eye))).to_track_quat("-Z", "Y").to_euler()

    for i, (eye, at, lumen, w, h, radius, color, shadow) in enumerate(lamps):
        light = bpy.data.lights.new(f"Bay_{i}", "AREA")
        light.shape = "RECTANGLE"
        # Экспозиция Cycles откалибрована для этого бокса, свет UE в люменах.
        light.energy, light.size, light.size_y = lumen * .049, w * .01, h * .01
        light.color, light.use_shadow = color, shadow
        light.use_custom_distance, light.cutoff_distance = True, radius * .01
        aim(op(light.name, light), eye, at)

    if args.inspection_light:
        light = bpy.data.lights.new("Переноска в салоне", "AREA")
        light.shape = "DISK"
        light.energy, light.size = 9., .35
        aim(op(light.name, light), (-5, 11, 126), (28, -13, 62))

    cam = op("Осмотр", bpy.data.cameras.new("Камера"))
    scene.camera = cam
    cam.data.sensor_fit = "HORIZONTAL"
    cam.data.sensor_width = 36
    cam.data.clip_start = .01
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.render.threads_mode, scene.render.threads = "FIXED", args.threads
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 4
    scene.cycles.diffuse_bounces = 1
    scene.cycles.glossy_bounces = 3
    scene.cycles.transparent_max_bounces = 12
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 4
    scene.render.use_persistent_data = True
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.render.resolution_x, scene.render.resolution_y = args.width, round(args.width * 9 / 16)
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    args.out.mkdir(exist_ok=True, parents=True)
    for i, (t, eye, target, fov, pose) in enumerate(frames):
        ride.apply(pose or [0.] * 18, center, orient, car["wheels"][0]["position"][2])
        aim(cam, eye, target)
        cam.data.lens = .5 * cam.data.sensor_width / math.tan(math.radians(fov) / 2)
        if abs(math.degrees(cam.data.angle_x) - fov) > .001:
            raise ValueError(f"Угол {fov}° за пределами объектива Blender")
        scene.render.filepath = str(args.out.resolve() / f"{i:04d}.png")
        print(f"{body} {i:04d} {t:.3f} с, горизонтальный угол {fov:g}°", flush=True)
        bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--garage", type=Path, required=True)
    parser.add_argument("--panels", type=Path, required=True)
    parser.add_argument("--wheels", type=Path, help="Каталог колёс, иначе модели из meshes")
    parser.add_argument("--stickers", type=Path, help="PosadkaInk::Pixels[0], 2048×2048 BGRA без заголовка")
    parser.add_argument("--wheel-build", type=Path, help="Сменные колёса Matiz, «Самары», 2110, 2111, 2112, 1118, 2170, Tico или Lanos с тормозами из FleetWheels")
    parser.add_argument("--rim-paint", type=Path, help="JSON с четырьмя зонами эмали заводских дисков")
    parser.add_argument("--brakes", type=Path, help="Отдельные неподвижные узлы, выгруженные тестом FactoryBrake")
    parser.add_argument("--inspection-light", action="store_true", help="Подсветить салон для проверки деталей")
    parser.add_argument("--trace", type=Path, required=True)
    parser.add_argument("--paint", type=int, help="Индекс эмали из меню Сарая, только для просмотра")
    parser.add_argument("--bonnet", action="store_true", help="Сборка из модулей Сарая, капот 64°")
    parser.add_argument("--model", type=int, choices=range(7), default=0)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--source", type=Path, default=UNREAL / "Content/PosadkaData")
    parser.add_argument("--width", type=int, default=800)
    parser.add_argument("--samples", type=int, default=4)
    parser.add_argument("--threads", type=int, default=2)
    options = parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else None)
    if options.width < 16 or min(options.samples, options.threads) < 1:
        parser.error("Нужна ширина от 16 пикселей, хотя бы один сэмпл и один поток")
    if (options.bonnet or options.paint is not None) and (
            options.model or options.rim_paint or options.stickers or options.wheel_build or
            options.wheels or options.brakes or (options.panels / "lineup.json").exists()):
        parser.error("Для --paint и --bonnet используйте модель 0 без сторонних комплектов")
    render(options)
