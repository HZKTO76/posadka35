"""Локальный импорт автомобиля через Blender 4.3. См. sketch_vehicle.md.

Сначала --inspect создаёт редактируемую карту деталей. Затем --map выпускает
файлы P35M для отдельного каталога. Не обращается к сайту и не запускает
скрипты из моделей. Все позиции и габариты в готовых файлах в см Unreal.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

DATA = Path(__file__).resolve().parents[2] / "unreal" / "Content" / "PosadkaData"
SOURCE = {
    "priora": (4, "partner", 21, "blender aboba (@faffdf)", "priora-1551b8223bdf4d78ab3e8e568530836d"),
    "samara": (3, "torp", 20, "Myedsu", "lada-samara-2114-cfc192bd8b56412bb16e5801e8634d8d"),
}
PANELS = ("body", "hood", "front_bumper", "rear_bumper", "engine", "headlight_l", "headlight_r",
          "grille", "fender_l", "fender_r", "door_fl", "door_fr", "door_rl", "door_rr", "boot")
WHEELS = ("wheel_fl", "wheel_fr", "wheel_rl", "wheel_rr")
PARTS = PANELS + WHEELS
MATERIALS = {"surface": 1, "glass": 2, "head": 3, "tail": 4, "clear": 5}
AXES = {"+X": (1, 0, 0), "-X": (-1, 0, 0), "+Y": (0, 1, 0), "-Y": (0, -1, 0)}


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write(path, obj, pretty=False):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(obj, ensure_ascii=False, indent=2 if pretty else None,
                               separators=None if pretty else (",", ":"), allow_nan=False), encoding="utf-8")


def load(path):
    import bpy
    bpy.context.preferences.filepaths.use_scripts_auto_execute = False
    bpy.ops.wm.read_factory_settings(use_empty=True)
    kind = path.suffix.lower()
    if kind in (".glb", ".gltf"):
        result = bpy.ops.import_scene.gltf(filepath=str(path))
    elif kind == ".obj":
        result = bpy.ops.wm.obj_import(filepath=str(path), use_split_objects=True, use_split_groups=True)
    elif kind == ".fbx":
        result = bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False, use_custom_props=False,
                                          use_image_search=False)
    else:
        raise ValueError("Используйте распакованный GLB, glTF, OBJ или FBX")
    if "FINISHED" not in result:
        raise ValueError("Blender не импортировал исходник")


def vectors(items, field, n, dtype):
    import numpy as np
    data = np.empty((len(items), n), dtype=dtype)
    items.foreach_get(field, data.ravel())
    return data


def sections():
    """Связь треугольников с материалами после трансформаций Blender, без смены UV-швов."""
    import bpy
    import numpy as np
    for obj in sorted(bpy.context.scene.objects, key=lambda obj: obj.name):
        if obj.type != "MESH" or not obj.data.polygons:
            continue
        m = obj.data
        m.calc_loop_triangles()
        transform = np.array(obj.matrix_world)
        linear = transform[:3, :3]
        points = vectors(m.vertices, "co", 3, "f") @ linear.T + transform[:3, 3]
        indices = vectors(m.loop_triangles, "loops", 3, "i")
        if np.linalg.det(linear) < 0:
            indices = indices[:, ::-1]
        faces = vectors(m.loop_triangles, "material_index", 1, "i").ravel()
        corner = vectors(m.loops, "vertex_index", 1, "i").ravel()
        normals = vectors(m.corner_normals, "vector", 3, "f") @ np.linalg.inv(linear)
        uv = vectors(m.uv_layers.active.data, "uv", 2, "f") if m.uv_layers.active else np.zeros((len(corner), 2))
        color = m.color_attributes.active_color
        colors = vectors(color.data, "color", 4, "f") if color else None
        for slot in np.unique(faces):
            mat = obj.material_slots[slot].material if slot < len(obj.material_slots) else None
            loops = indices[faces == slot].ravel()
            xyz = points[corner[loops]]
            if not np.isfinite(xyz).all():
                raise ValueError(f"Нечисловые координаты в {obj.name}")
            vertex = colors[corner[loops] if color.domain == "POINT" else loops, :3] if color else 1.
            yield (obj.name, int(slot), mat.name if mat else ""), mat, xyz, normals[loops], uv[loops], vertex


def infer(obj, mat):
    name = re.sub(r"[^a-zа-я0-9]+", "_", obj.casefold()).strip("_")
    part = next((p for p in PARTS if name == p or name.startswith(p + "_")), "")
    label = mat.casefold()
    finish = ("paint" if re.search("paint|эмаль|краска", label) else
              "glass" if re.search("glass|стекл", label) else
              "tail" if "taillight" in label else
              "head" if "headlight" in label else "surface")
    return part, finish


def inspect_model(model, digest):
    rows = []
    for (obj, slot, material), _, points, *_ in sections():
        part, finish = infer(obj, material)
        rows.append(dict(object=obj, slot=slot, material=material, part=part, finish=finish,
                         triangles=len(points)//3, bounds=[points.min(0).tolist(), points.max(0).tolist()]))
    if not rows:
        raise ValueError("Нет треугольников")
    return dict(model=model, sha256=digest, forward="+Y", rows=rows)


def pigment(mat, uv, cache):
    """Линейное альбедо. Прямое подключение Base Color запекается в вершины."""
    import numpy as np
    if not mat:
        return np.ones(3)
    bsdf = next((n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"), None) if mat.use_nodes else None
    if not bsdf:
        return np.array(mat.diffuse_color[:3])
    base = bsdf.inputs["Base Color"]
    if not base.is_linked:
        return np.array(base.default_value[:3])
    node = base.links[0].from_node
    if node.type != "TEX_IMAGE":
        print("Сложный граф материала, использую базовый цвет:", mat.name)
        return np.array(base.default_value[:3])
    image = node.image
    if not image or min(image.size) <= 0 or image.channels < 3:
        raise ValueError("Нет текстуры для " + mat.name)
    if image.name not in cache:
        raw = np.empty(len(image.pixels), dtype="f")
        image.pixels.foreach_get(raw)
        cache[image.name] = raw.reshape(image.size[1], image.size[0], image.channels)
    x, y = np.floor((uv % 1.) * image.size[:]).astype(int).T
    return cache[image.name][y, x, :3]


def geometry(config, wheels, radius):
    import numpy as np
    front = np.array(AXES[config["forward"]], dtype=float)
    # Левосторонние оси UE. Отражение уже инвертирует обход треугольников.
    axes = np.array([front, np.cross(front, [0, 0, 1]), [0, 0, 1]])
    groups = {name: [] for name in PARTS}
    lookup = {(row["object"], row["slot"], row["material"]): row for row in config["rows"]}
    if len(lookup) != len(config["rows"]):
        raise ValueError("Повтор секции в карте")
    for key, mat, xyz, normals, uv, vertex in sections():
        if key not in lookup:
            raise ValueError(f"Нет секции в карте: {key}")
        row = lookup.pop(key)
        part = row["part"]
        if part == "skip":
            continue
        if part not in groups or row["finish"] not in (*MATERIALS, "paint"):
            raise ValueError(f"Укажите part и finish для {key}")
        if part in WHEELS and row["finish"] == "paint":
            raise ValueError("Колёса не используют эмаль кузова")
        if row["finish"] == "head" and part not in ("headlight_l", "headlight_r"):
            raise ValueError("Секция head должна принадлежать передней фаре")
        if row["finish"] == "tail" and part != "body":
            raise ValueError("Секция tail должна принадлежать неподвижной части кузова")
        groups[part].append((row["finish"], mat, xyz @ axes.T, normals @ axes.T, uv, vertex))
    if lookup:
        raise ValueError("Карта содержит отсутствующие секции")
    missing = [name for name, rows in groups.items() if not rows]
    if missing:
        raise ValueError("Разделите и назначьте детали: " + ", ".join(missing))
    # Привязка по четырём ступицам, без подстановки штатной геометрии.
    centres, radii = [], []
    for part in WHEELS:
        p = np.concatenate([row[2] for row in groups[part]])
        extent = np.ptp(p, axis=0)
        if min(extent) <= 0 or not .8 < extent[0]/extent[2] < 1.2:
            raise ValueError(f"Проверьте ось и диаметр {part}")
        centres.append((p.min(0)+p.max(0))*.5)
        radii.append(extent[2]*.5)
    mount = np.array([w["position"] for w in wheels])
    hubs = np.array(centres)
    base = hubs[:2, 0].mean()-hubs[2:, 0].mean()
    tracks = hubs[1::2, 1]-hubs[::2, 1]
    if base <= 0 or min(tracks) <= 0 or min(radii) < .8*max(radii):
        raise ValueError("Перепутаны колёса либо направление forward")
    scale = np.array([(mount[0, 0]-mount[2, 0])/base,
                      (mount[1::2, 1]-mount[::2, 1]).mean()/tracks.mean(), radius/np.mean(radii)])
    if scale.min() <= 0 or scale.max() > 1.45*scale.min():
        raise ValueError("Проверьте колёсную базу, колею и размер шин")
    offset = mount.mean(0)-hubs.mean(0)*scale
    for name in PARTS:
        if name in WHEELS:
            i = WHEELS.index(name)
            scale = np.full(3, radius/radii[i])
            offset = -hubs[i]*scale
        for _, _, xyz, normals, *_ in groups[name]:
            xyz *= scale
            xyz += offset
            normals /= scale
            length = np.linalg.norm(normals, axis=1)
            if not np.isfinite(length).all() or length.min() <= 0 or np.abs(xyz).max() > 350:
                raise ValueError("Неверные координаты или нормали: " + name)
            normals /= length[:, None]
    # Индексы физики задают разные петли дверей. Перепутанные стороны
    # при продолжении импорта вызвали бы отрыв другой панели при ударе.
    def centre(part):
        pts = np.concatenate([row[2] for row in groups[part]])
        return (pts.min(0)+pts.max(0))*.5

    for side, sign in (("l", -1), ("r", 1)):
        for prefix in ("headlight_", "fender_", "door_f", "door_r"):
            part = prefix+side
            if sign*centre(part)[1] < 1:
                raise ValueError("Проверьте сторону детали " + part)
        if centre("door_f"+side)[0] <= centre("door_r"+side)[0]:
            raise ValueError("Передняя и задняя дверь перепутаны")
    if centre("hood")[0] <= centre("boot")[0] or centre("front_bumper")[0] <= centre("rear_bumper")[0]:
        raise ValueError("Перепутаны передние и задние панели")
    return groups


def steering(data, body):
    """Штатная секция руля нужна только для SplitSteering цельного меша трафика."""
    cabin = DATA.parents[1]/"Source/Posadka35/PosadkaCabin.h"
    text = cabin.read_text(encoding="utf-8")
    start = int(re.search(r'Make\("' + body + r'",[^\n]*?,(\d+)\)', text)[1])
    count = int(re.search(r"SteeringVertices\s*=\s*(\d+)", text)[1])
    # Взять ровно исходный руль, с уже применённым сдвигом точки крепления.
    with (data/f"meshes/{body}.p35").open("rb") as src:
        magic, version, sections = struct.unpack("<4sII", src.read(12))
        if magic != b"P35M" or version != 1 or sections < 2:
            raise ValueError("Нет базового кузова " + body)
        _, nv, ni = struct.unpack("<III", src.read(12))
        src.seek(nv*36+ni*4, 1)
        mid, nv, ni = struct.unpack("<III", src.read(12))
        if mid != 1 or nv != ni or start+count > nv or start%3 or count%3:
            raise ValueError("Секция руля не совпадает с PosadkaCabin.h")
        src.seek(start*36, 1)
        wheel = src.read(count*36)
        if len(wheel) != count*36:
            raise ValueError("Секция руля обрезана")
        return start, wheel


def fit_steering(vertices, steer):
    """Вставляем руль на штатном смещении. Доводим MI_1 делением рёбер без дубликатов граней."""
    import numpy as np
    start, wheel = steer
    faces = vertices.reshape(-1, 3)
    while faces.size < start:
        # При нехватке треугольников делим самые длинные рёбра. Центры рёбер
        # лежат точно на исходных гранях, UV, цвет и нормаль интерполируются.
        p = faces["position"]
        length = np.sum((p-np.roll(p, -1, axis=1))**2, axis=2)
        n = min(len(faces), (start-faces.size)//3)
        order = np.argsort(-length.max(axis=1), kind="stable")
        take = order[:n]
        edge = length[take].argmax(axis=1)
        a, b, c = (faces[take, (edge+k)%3] for k in range(3))
        midpoint = np.empty_like(a)
        for key in ("position", "normal", "uv"):
            midpoint[key] = (a[key]+b[key])*.5
        normals = midpoint["normal"]
        norm = np.linalg.norm(normals, axis=1)
        normals[norm<=1e-6] = a["normal"][norm<=1e-6]
        normals[norm>1e-6] /= norm[norm>1e-6, None]
        midpoint["color"] = (a["color"].astype("u2")+b["color"]+1)//2
        faces = np.concatenate((faces[order[n:]], np.stack((a, midpoint, c), axis=1),
                                np.stack((midpoint, b, c), axis=1)))
    plain = faces.ravel()
    return np.concatenate((plain[:start], np.frombuffer(wheel, dtype=vertices.dtype), plain[start:]))


def pack(rows, paint, cache, steer=None):
    import numpy as np
    sections_by_id = {}
    vertex_type = np.dtype([("position", "<3f4"), ("normal", "<3f4"), ("uv", "<2f4"), ("color", "4u1")])
    for finish, mat, xyz, normals, uv, color in rows:
        index = paint if finish == "paint" else MATERIALS[finish]
        vertices = np.empty(len(xyz), dtype=vertex_type)
        vertices["position"], vertices["normal"] = xyz, normals
        if not np.isfinite(uv).all():
            raise ValueError("Неверные UV")
        vertices["uv"] = uv
        vertices["uv"][:, 1] = 1.-uv[:, 1]
        rgb = color * (1. if finish == "paint" else pigment(mat, uv, cache))
        if finish == "paint" and np.ndim(rgb):
            rgb = np.maximum(.036, np.mean(rgb, axis=1, keepdims=True))
        vertices["color"][:, :3] = np.rint(np.clip(rgb, 0., 1.)*255)
        vertices["color"][:, 3] = 255
        tri = vertices["position"].reshape(-1, 3, 3)
        area = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
        valid = np.linalg.norm(area, axis=1) > 1e-7
        if not valid.any():
            raise ValueError(f"Вырожденная секция {index}")
        sections_by_id.setdefault(index, []).append(vertices.reshape(-1, 3)[valid].ravel())
    # В слоте 1 цельного кузова материал MI_1, как ожидает SteeringSplit.
    order = sorted(sections_by_id, key=lambda index: -1 if index == paint else index)
    out = bytearray(struct.pack("<4sII", b"P35M", 1, len(order)))
    nv = nt = 0
    for index in order:
        raw = np.concatenate(sections_by_id[index])
        if index == 1 and steer is not None:
            vertices = fit_steering(raw, steer)
            ids = np.arange(len(vertices), dtype="<u4")
        else:
            vertices, ids = np.unique(raw, return_inverse=True)
        out.extend(struct.pack("<III", index, vertices.size, ids.size))
        out.extend(vertices.tobytes())
        out.extend(ids.astype("<u4").tobytes())
        nv += vertices.size
        nt += ids.size//3
    if nv > 524288 or nt > 524288:
        raise ValueError("Превышен бюджет RefineBody")
    return out, dict(vertices=nv, triangles=nt, sections=len(order), materials=order)


def export(args, config, out):
    index, body, paint, author, slug = SOURCE[args.model]
    world = read(args.data/"runtime/world.json")
    vehicle = world["vehicles"][index]
    stats = read(args.data/"stats.json")
    materials = read(args.data/"materials.json")
    if vehicle["body"] != body or materials[paint]["type"] != "Paint" or len(vehicle["wheels"]) != 4:
        raise ValueError("Несовместимый каталог PosadkaData")
    license_note = "CC BY 4.0 https://creativecommons.org/licenses/by/4.0/" if index == 4 else args.permission
    if not license_note or not license_note.strip():
        raise ValueError("Samara 2114: укажите условия разрешения правообладателя через --permission")
    groups = geometry(config, vehicle["wheels"], vehicle["radius"])
    cache = {}
    assets = {}
    for i, key in enumerate(PARTS):
        data, meta = pack(groups[key], paint, cache)
        if i == 0 and meta["materials"][:2] != [paint, 1]:
            raise ValueError("Корпусу нужны секции paint и surface")
        # RequiresFleetEnamel в PosadkaEnamel.cpp для моделей 3 и 4.
        if (i <= 3 or 8 <= i < len(PANELS)) and paint not in meta["materials"]:
            raise ValueError(f"Для {key} нужна секция paint")
        if i == 0 and 4 not in meta["materials"]:
            raise ValueError("Нужна секция tail в body для задних фонарей")
        if i in (5, 6) and 3 not in meta["materials"]:
            raise ValueError(f"Для {key} нужна секция head")
        if key in PANELS:
            name = f"panels/{body}_{i}.p35"
        else:
            wheel = vehicle["wheels"][WHEELS.index(key)]
            asset = f"{body}_local_{key}"
            wheel["model"] = asset
            name = f"meshes/{asset}.p35"
        assets[key] = (name, data, meta)
    # У машин свободного потока — один меш до аварии и те же 15
    # деталей после. Не оставляем старый кузов донора в кадре.
    rows = [row for key in PANELS for row in groups[key]]
    shell, shell_meta = pack(rows, paint, cache, steering(args.data, body))
    assets["traffic"] = (f"meshes/{body}.p35", shell, shell_meta)
    for key in (*WHEELS, "traffic"):
        path, _, meta = assets[key]
        stats[Path(path).stem] = {k: meta[k] for k in ("vertices", "triangles", "sections")}
    info = dict(model=args.model, donor=index, body=body, source=args.source.name, sha256=config["sha256"],
                author=author, url="https://sketchfab.com/3d-models/"+slug, license=license_note,
                changes="Split panels, fitted axles, converted materials, embedded game steering for traffic, triangulated P35M in UE centimetres.",
                parts={key: dict(path=name, **meta) for key, (name, _, meta) in assets.items()})
    already_imported = "localOverride" in vehicle
    vehicle["localOverride"] = f"{body}_source.json"
    if out.exists() or out.is_relative_to(args.data) or out.is_relative_to(DATA.resolve()):
        raise ValueError("Выберите новый каталог вне PosadkaData")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        stage = Path(tmp)/"PosadkaData"
        if args.copy_data:
            shutil.copytree(args.data, stage)
            # Производные кузова строятся по исходным швам. При повторном
            # импорте не подменяем серийный комплект предыдущей версией GLB.
            if not already_imported:
                donors = stage/"donors"
                donors.mkdir(exist_ok=True)
                for k in range(len(PANELS)):
                    panel = stage/"panels"/f"{body}_{k}.p35"
                    if panel.is_file():
                        shutil.copyfile(panel, donors/panel.name)
        else:
            stage.mkdir()
        for name, data, _ in assets.values():
            (stage/name).parent.mkdir(parents=True, exist_ok=True)
            (stage/name).write_bytes(data)
        write(stage/vehicle["localOverride"], info, True)
        write(stage/f"{body}_map.json", config, True)
        if args.copy_data:
            write(stage/"runtime/world.json", world)
            write(stage/"stats.json", stats)
        else:
            write(stage/f"{body}_vehicle.json", vehicle, True)
        stage.rename(out)
    print(f"{body}: {len(assets)} P35M, {sum(x[2]['triangles'] for x in assets.values())} треугольников — {out}")


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", choices=SOURCE)
    parser.add_argument("source", type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--inspect", type=Path, help="новый JSON с картой объектов")
    mode.add_argument("--map", type=Path, help="проверенная карта объектов")
    parser.add_argument("--permission", help="условия разрешения автора Samara")
    parser.add_argument("--out", type=Path, help="новая папка вне PosadkaData")
    parser.add_argument("--copy-data", action="store_true", help="экспорт полной локальной копии PosadkaData")
    parser.add_argument("--data", type=Path, default=DATA, help="каталог донора, только чтение")
    parser.add_argument("--blender", default="blender")
    args = parser.parse_args(argv)
    if "bpy" not in sys.modules:
        code = subprocess.call([args.blender, "--background", "--factory-startup", "--disable-autoexec",
                                "-t", "2", "--python-exit-code", "1", "-P", str(Path(__file__).resolve()), "--", *argv])
        raise SystemExit(code)
    args.data = args.data.resolve()
    digest = hashlib.sha256(args.source.read_bytes()).hexdigest()
    load(args.source.resolve())
    if args.inspect:
        if args.inspect.exists() or any(args.inspect.resolve().is_relative_to(p) for p in (args.data, DATA.resolve())):
            raise ValueError("Выберите новый файл карты вне PosadkaData")
        write(args.inspect, inspect_model(args.model, digest), True)
        print("Карта деталей:", args.inspect)
    else:
        config = read(args.map)
        if config["sha256"] != digest or config["model"] != args.model:
            raise ValueError("Карта относится к другому исходнику")
        out = args.out or args.source.with_name(args.source.stem+"-P35")
        export(args, config, out.resolve())


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:])
