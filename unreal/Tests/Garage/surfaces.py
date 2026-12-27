r"""Просмотр P35M с картами Workshop в Cycles 4.3, без запуска UE.

Параметры те же, что у tools/unreal/garage_review.py. Например, из корня
после экспорта BayDetails и Coachwork по README.md с установленным bpy:

    python unreal/Tests/Garage/surfaces.py --garage out/garage.p35 \
        --panels out/panels --trace unreal/Tests/Garage/scans.txt --out out/pbr \
        --paint 14 --threads 4 --width 1088 --samples 10

Для сравнения материалов запустите tools/unreal/garage_review.py с теми же
параметрами и --out out/original. Чёрный «Сарай» снят в общем плане и спереди,
следом идут верстак, кирпич, штукатурка у выхода и бетон. Для осмотра щита
с ключами и защитной решётки плафона замените scans.txt на fittings.txt.
Для финального общего плана, карты с цоколем и ковра используйте atlas.txt.
В превью микрорельеф и маски износа приблизительны. Затухание нитей зависит
от расстояния до камеры, в UE используются экранные производные.
"""
from pathlib import Path
import runpy
import sys
from unittest.mock import patch

import numpy as np

TOOLS = Path(__file__).resolve().parents[3] / "tools" / "unreal"
sys.path.insert(0, str(TOOLS))
try:
    import garage_materials
    import garage_review
finally:
    sys.path.pop(0)

# Проекция 2×2 м для стен и металла. UV0 остаётся у пола и базовых карт.
DETAIL_UV = "WorkshopMeters"


def project(room):
    """Касательные normal map совпадают с осями проекции WORKSHOP."""
    for mesh in room.meshes.values():
        old = mesh.uv_layers.active.name
        uv = mesh.uv_layers.new(name=DETAIL_UV, do_init=False)
        # Reader всегда создаёт треугольники в метрах с инверсией Y.
        vertices = np.empty((len(mesh.vertices), 3), np.float32)
        normals = np.empty((len(mesh.polygons), 3), np.float32)
        indices = np.empty(len(mesh.loops), np.int32)
        mesh.vertices.foreach_get("co", vertices.ravel())
        mesh.polygons.foreach_get("normal", normals.ravel())
        mesh.loops.foreach_get("vertex_index", indices)
        x, y, z = vertices[indices].T
        nx, ny, nz = np.repeat(np.abs(normals), 3, axis=0).T
        horizontal = nz > np.maximum(nx, ny)
        u = np.where(horizontal | (nx <= ny), x, -y)
        v = np.where(horizontal, y, z)
        uv.data.foreach_set("uv", np.column_stack((u, v)).ravel() * .5)
        mesh.uv_layers.active = mesh.uv_layers[old]
        mesh.uv_layers[old].active_render = True


class Surface(garage_materials.Bay):
    def vector(self, op, left, right=None):
        node = self.g.nodes.new("ShaderNodeVectorMath")
        node.operation = op
        self.put(node.inputs[0], left)
        if right is not None:
            self.put(node.inputs["Scale" if op == "SCALE" else 1], right)
        return node.outputs[0]

    def scan(self, asset, uv):
        def sample(suffix):
            node = self.g.nodes.new("ShaderNodeTexImage")
            node.image = self.image(f"g_{asset}{suffix}", grey=bool(suffix))
            node.extension = "REPEAT"
            self.put(node.inputs["Vector"], uv)
            return node.outputs["Color"]

        return sample(""), self.split(sample("_nr"))

    def limit(self, rgb, lo, hi):
        lower = self.vector("MAXIMUM", rgb, (lo,) * 3)
        return self.vector("MINIMUM", lower, (hi,) * 3)

    def relief(self, red, green, layer, strength=1., prior=.4):
        # RG — кодированные компоненты OpenGL, синий канал занимает roughness.
        x, y = self.lin(-1., 2., red), self.lin(-1., 2., green)
        xy = self.add(self.mul(x, x), self.mul(y, y))
        z = self.math("SQRT", self.math("MAXIMUM", .10, self.lin(1., -1., xy)))
        normal = self.g.nodes.new("ShaderNodeNormalMap")
        normal.uv_map = layer
        self.put(normal.inputs["Color"], self.vec(red, green, self.lin(.5, .5, z)))
        self.put(normal.inputs["Strength"], strength)
        result = normal.outputs["Normal"]
        if prior:
            # Приводим к общему пространству до сложения рельефа с UV0.
            flat = self.g.nodes.new("ShaderNodeNewGeometry").outputs["Normal"]
            old = self.vector("SUBTRACT", self.get("Normal"), flat)
            result = self.vector("NORMALIZE", self.vector("ADD", result, self.vector("SCALE", old, prior)))
        self.put(self.b["Normal"], result)

    def floor(self):
        u, v, _ = self.split(self.uv)
        uv = self.vec(self.mul(u, 20./3.), self.lin(1.-20./3., 20./3., v))
        color, (red, green, rough) = self.scan("slab", uv)
        normalized = self.limit(self.vector("DIVIDE", color, (.093, .094, .090)), .24, 2.55)
        x, y, _ = self.split(self.orig)
        finish, oil, cloud = self.tex("concrete")
        seep = self.tex("concrete", (self.add(.146, self.mul(.184, x), self.mul(.138, y)),
                                     self.add(.146, self.mul(.138, x), self.mul(-.184, y))))[2]
        polished = self.smooth(self.add(self.mul(.55, seep), self.mul(.45, cloud),
                                        self.lin(.1024, -.16, finish)), .42, .70)
        wear = self.math("MINIMUM", 1., self.add(self.mul(.63, polished), self.mul(.89, self.smooth(oil, .046, .34))))
        super().build()
        modulation = self.mix(normalized, 1., self.mul(.38, wear), "MIX")
        base = self.mix(self.get("Base Color"), modulation)
        # Те же четыре уголка на бетоне, смягчение границ в Cycles фиксировано.
        def stripe(a, b, center, middle, extent):
            distance = self.math("ABSOLUTE", self.add(self.math("ABSOLUTE", a), -center))
            length = self.math("ABSOLUTE", self.add(self.math("ABSOLUTE", b), -middle))
            return self.math("MAXIMUM", distance, self.add(length, -extent))

        band = self.math("MINIMUM", stripe(y, x, 1.63, 2.02, .94), stripe(x, y, 2.96, 1.37, .26))
        flakes = self.smooth(self.add(self.mul(.49, cloud), self.mul(.31, seep), self.mul(.2, rough)), .36, .59)
        paint = self.mul(.83, flakes, self.lin(1., -.84, self.smooth(oil, .046, .34)),
                         self.lin(1., -1., self.smooth(band, .031, .043)))
        self.put(self.b["Base Color"], self.mix(base, (2.65, 1.65, .36), paint))
        grain = self.add(self.get("Roughness"), self.lin(-.4505, .85, rough), self.mul(-.08, polished))
        self.scalar("Roughness", self.add(grain, self.mul(paint, self.lin(.49, -1., grain))), .17, .96)
        self.relief(red, green, "UV0", self.lin(1., -.53, wear))

    def walls(self, uv):
        brick = self.row["roughness"] < .87
        color, (red, green, rough) = self.scan("brick" if brick else "plaster", uv)
        if brick:
            # Заменяем исходную кладку вместе со швами, сохраняя окраску вершин.
            tint = self.g.nodes.new("ShaderNodeVertexColor")
            tint.layer_name = "Tint"
            r, g, b = self.split(color)
            grey = self.add(self.mul(.31, r), self.mul(.59, g), self.mul(.10, b))
            wash = self.mix(color, grey, .42, "MIX")
            rgb = self.vector("SCALE", self.mix(tint.outputs["Color"], wash), 1.36)
        else:
            normalized = self.limit(self.vector("DIVIDE", color, (.407, .367, .351)), .21, 1.85)
            rgb = self.mix(self.get("Base Color"), normalized)
        self.put(self.b["Base Color"], rgb)
        self.put(self.b["Roughness"], rough)
        super().build()
        self.relief(red, green, DETAIL_UV, prior=0. if brick else .39)

    def enamel(self, uv, atlas):
        u, v, _ = self.split(uv)
        z = self.split(self.orig)[2]
        if atlas:
            s, t, _ = self.split(self.uv)
            carton = self.mul(self.math("LESS_THAN", t, .21875), self.math("GREATER_THAN", s, .4375),
                              self.math("LESS_THAN", s, .546875))
            mask = self.lin(1., -1., carton)
        else:
            metal, rough = self.get("Metallic"), self.get("Roughness")
            mask = self.mul(self.smooth(metal, .31, .55), self.smooth(rough, .22, .48))
            # Пыль только на обращённых вверх гранях и потёртости металла.
            up = self.split(self.g.nodes.new("ShaderNodeNewGeometry").outputs["Normal"])[2]
            wipe = self.tex("concrete", (self.add(self.mul(.576, u), self.mul(.432, v)),
                                         self.add(self.mul(.432, u), self.mul(-.576, v))))[2]
            grime = self.mul(self.lin(.88, -.61, self.smooth(z, 0., .78)), self.smooth(wipe, .31, .71))
            dust = self.mul(self.smooth(up, .65, .96), self.lin(.16, .36, grime), self.smooth(wipe, .26, .68))
            scratch = self.tex("mineral", (self.mul(.34, u), self.mul(-7.6, v)))[2]
            cut = self.mul(self.smooth(metal, .05, .65), self.smooth(scratch, .66, .9))
            matte = self.mix(self.get("Base Color"), (.184, .157, .117), dust, "MIX")
            self.put(self.b["Base Color"], self.mix(matte, self.lin(1., .12, cut)))
            self.scalar("Roughness", self.add(rough, self.mul(dust, self.lin(.87, -1., rough)), self.mul(-.19, cut)))
            self.scalar("Metallic", self.mul(metal, self.lin(1., -1., dust)), 0.)
        super().build()
        color, (red, green, rough) = self.scan("enamel", uv)
        r, _, b = self.split(color)
        rust = self.mul(mask, self.smooth(self.add(r, self.mul(-1., b)), .11, .16),
                        self.lin(1., -.23, self.smooth(z, .08, 1.12)))
        pigment = self.limit(self.vector("DIVIDE", color, (.1854, .157, .0941)), .34, 1.84)
        worn = self.mix(self.get("Base Color"), pigment, self.mul(.63, mask))
        self.put(self.b["Base Color"], self.mix(worn, (.15, .055, .014), self.mul(.55, rust), "MIX"))
        self.scalar("Roughness", self.add(self.get("Roughness"), self.mul(mask, self.lin(-.82, 1., rough)),
                                           self.mul(.21, rust)), .14, .97)
        self.scalar("Metallic", self.mul(self.get("Metallic"), self.lin(1., -1., rust)), 0.)
        self.relief(red, green, DETAIL_UV, self.mul(1.85, mask), prior=1.)

    def prints(self, uv, poster):
        # Разные участки одной карты. Печатный рисунок и сгибы оставляем
        # из штатного просмотра, верхний материал выбираем как в WORKSHOP.
        super().build()
        add, mul, lin = self.add, self.mul, self.lin
        u, v, _ = self.split(uv)
        s, image_v, _ = self.split(self.uv)
        t = lin(1., -1., image_v)
        left = self.math("LESS_THAN", s, .5)
        paper = 1. if poster else mul(left, self.math("LESS_THAN", t, .328125))
        pile = 0. if poster else mul(left, self.math("GREATER_THAN", t, .328125), self.math("LESS_THAN", t, .65625))
        skirt = 0. if poster else self.math("GREATER_THAN", t, .835)
        thread = self.tex("mineral", (mul(3.8, u), mul(-3.8, v)))
        r, g, b = [lin(-.5, 1., c) for c in thread]
        patina = self.tex("concrete", (mul(.76, u), mul(-.76, v)))[2]
        rgb = self.get("Base Color")
        if poster:
            # В том же материале при U > 1 используются отдельные этикетки.
            labels = self.g.nodes.new("ShaderNodeTexImage")
            labels.image = self.image("g_labels", grey=False)
            labels.extension = "EXTEND"
            self.put(labels.inputs["Vector"], self.vec(lin(-1., 1., s), image_v))
            tint = self.g.nodes.new("ShaderNodeVertexColor")
            tint.layer_name = "Tint"
            pigment = self.mix(labels.outputs["Color"], tint.outputs["Color"])
            rgb = self.mix(rgb, pigment, self.math("GREATER_THAN", s, 1.), "MIX")
            self.put(self.b["Base Color"], rgb)
        cr, cg, cb = self.split(rgb)
        ink = lin(1., -1., self.smooth(add(mul(.21, cr), mul(.72, cg), mul(.07, cb)), .055, .42))
        printed = add(.66 if poster else .80, mul(-.085, ink), mul(.19, b))
        if poster:
            self.scalar("Roughness", printed, .49, .92)
            self.relief(lin(.5, .095, r), lin(.5, .095, g), DETAIL_UV, prior=0.)
            return

        # Угловое разрешение примерно 1 мрад при ширине 1088 и поле 60°.
        # С расстоянием приглушаем регулярный рисунок волокон.
        depth = self.g.nodes.new("ShaderNodeCameraData").outputs["View Distance"]
        detail = lin(1., -1., self.smooth(depth, 2., 12.))
        close = mul(pile, lin(1., -1., self.smooth(depth, .65, 1.75)))
        wx = self.math("SINE", mul(12.5663706*278., u))
        wy = self.math("SINE", mul(-12.5663706*325., v))
        nap = mul(detail, b)
        weave = add(1., mul(.31, pile, nap), mul(.078, close, wx, wy))
        z = self.split(self.orig)[2]
        dirt = mul(lin(1., -1., self.smooth(z, 0., .72)), self.smooth(patina, .21, .73))
        fleck, (red, green, rough) = self.scan("plaster", uv)
        paint = self.limit(self.vector("DIVIDE", fleck, (.407, .367, .351)), .24, 1.65)
        surface = self.mix(rgb, paint, mul(.78, skirt))
        self.put(self.b["Base Color"], self.mix(surface, mul(weave, lin(1., -.35, mul(skirt, dirt)))))

        def blend(a, c, amount):
            return add(mul(lin(1., -1., amount), a), mul(amount, c))

        sign = add(.38, mul(.20, patina), mul(.22, b))
        wool = add(.895, mul(.14, nap), mul(.09, patina))
        base = blend(blend(sign, printed, paper), wool, pile)
        self.scalar("Roughness", blend(base, add(rough, -.24, mul(.12, dirt)), skirt), .24, .99)
        strength = add(.075, mul(.02, paper), mul(.08, pile))
        x = add(.5, mul(strength, r), mul(.0575, close, wx))
        y = add(.5, mul(strength, g), mul(.0575, close, wy))
        self.relief(blend(x, lin(.11, .78, red), skirt), blend(y, lin(.11, .78, green), skirt),
                    DETAIL_UV, prior=1.)

    def build(self):
        row = self.row
        if row["emission"] > 0:
            _, v, _ = self.split(self.uv)
            gain = self.math("MAXIMUM", 1., self.lin(1., -1., v))
            self.put(self.b["Emission Strength"], self.mul(row["emission"], gain))
            return
        uv_map = self.g.nodes.new("ShaderNodeUVMap")
        uv_map.uv_map = DETAIL_UV
        uv = uv_map.outputs["UV"]
        if row["normal"] and row["metallic"] <= .3:
            return self.floor() if row["roughness"] == .9 else self.walls(uv)
        if row["base"] and not row["normal"] and row["metallic"] == row["roughness"] == 1.:
            return self.enamel(uv, True)
        if row["base"] and not row["normal"] and row["metallic"] == 0. and row["roughness"] in (.73, .78):
            return self.prints(uv, row["roughness"] == .73)
        if not row["base"] or row["normal"]:
            return self.enamel(uv, False)
        super().build()


def decorate(room, folder):
    project(room)
    for index, material in room.materials.items():
        Surface(material, room.rows[index], folder).build()


if __name__ == "__main__":
    # Изменение ограничено сборкой материалов помещения. Модель, свет,
    # ракурсы, экспозиция и аргументы берутся из штатной проверки.
    with patch.object(garage_materials, "decorate", decorate):
        runpy.run_path(garage_review.__file__, run_name="__main__")
