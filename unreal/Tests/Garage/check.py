"""Проверка PNG и изолированного кода Garage без установленного редактора."""
import argparse
import ast
import json
from pathlib import Path
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
IMPORTER = ROOT / 'Content/Python/make_materials.py'
FOLDER = IMPORTER.parent / 'Workshop'


def inputs(source=None):
    # Не импортируем unreal и не запускаем код построения материалов.
    tree = ast.parse(IMPORTER.read_text(encoding='utf-8'))
    constants = {n.targets[0].id: n.value for n in tree.body
                 if isinstance(n, ast.Assign) and isinstance(n.targets[0], ast.Name)}
    data = ast.literal_eval(constants['WORKSHOP_MAPS'])
    albedo = ast.literal_eval(constants['WORKSHOP_ALBEDO'])
    maps = {**data, **albedo}
    sizes = {k: (w, h) for k, w, h in maps.values()}
    for n in tree.body:
        if isinstance(n, ast.Expr) and isinstance(n.value, ast.Call):
            call = n.value
            if ast.unparse(call.func) == 'WORKSHOP_SIZES.update':
                sizes.update({kw.arg: ast.literal_eval(kw.value) for kw in call.keywords})
    # Атласы дисков лежат здесь же, но импортируются в UI отдельно от M_Garage.
    rim_ui = ast.literal_eval(constants['RIM_UI'])
    all_sizes = {**sizes, **rim_ui}
    if sizes.keys() & rim_ui.keys() or all_sizes.keys() != {p.stem for p in FOLDER.glob('*.png')}:
        raise ValueError('Набор текстур не совпадает с импортёром')
    colors = ast.literal_eval(constants['WORKSHOP_COLORS'])
    if (len(maps) != len(data) + len(albedo) or len(sizes) != len(maps) + 3 or
            {k for k, _, _ in albedo.values()} != {*colors, 'g_labels'}):
        raise ValueError('Неверное разделение цветовых и линейных входов')
    scans = set(colors) | {k + '_nr' for k in colors}
    if not scans.issubset(sizes) or any(sizes[k] != sizes[k + '_nr'] for k in colors):
        raise ValueError('Нет парных карт цвета и рельефа')
    for name, size in all_sizes.items():
        with (FOLDER / (name + '.png')).open('rb') as f:
            if (f.read(16) != b'\x89PNG\r\n\x1a\n\0\0\0\rIHDR' or
                    struct.unpack('>IIBB', f.read(10)) != (*size, 8, 2 if name in scans else 6)):
                raise ValueError(f'{name} должен соответствовать типу PNG и размеру {size}')
    if source:
        # Проверяем на восстановленных данных именно те функции, которые
        # выбирают секции и GarageRole перед созданием экземпляров в UE.
        scope = {'struct': struct}
        for node in tree.body:
            if isinstance(node, ast.FunctionDef) and node.name in {'mesh_indices', 'workshop_role'}:
                exec(compile(ast.Module([node], type_ignores=[]), str(IMPORTER), 'exec'), scope)
        rows = json.loads((source / 'materials.json').read_text(encoding='utf-8'))
        ids = scope['mesh_indices'](source / 'meshes/garage.p35', rows)
        roles = {mid: scope['workshop_role'](rows[mid]) for mid in ids}
        if roles != {1: 4, 27: 1, 28: 4, 29: 0, 30: 2, 31: 2, 32: 3, 33: 6, 34: 2, 35: 5}:
            raise ValueError(f'Проверьте привязку MI_Garage к материалам экспорта {roles}')
        if [mid for mid in ids if roles[mid] == 2 and rows[mid]['roughness'] < .87] != [31]:
            raise ValueError('Кладка должна покрывать только кирпичную стену')
        print('Garage source MI OK', roles)
    print('Workshop RGB8 / RGBA8 OK', sizes)
    return ast.literal_eval(constants['WORKSHOP']), list(maps)


def shader(code, maps, dxc):
    # Интерфейс Custom node в make_materials.py. Все выходы оставляем
    # активными, чтобы компилятор проверял и нормали, и отражения.
    wrapper = """
#define PIXELSHADER 1
#define RAYTRACINGSHADER 0
#define Texture2DSample(T,S,U) T.Sample(S,U)
Texture2D """ + ", ".join(maps) + """;
SamplerState """ + ", ".join(k + "Sampler" for k in maps) + """;
float3 Tint;
float GarageRole, SourceRough, SourceMetal;
float3 main(float4 Pigment : COLOR, float3 LocalCM : TEXCOORD0,
            float3 Axis : TEXCOORD1, float2 Texcoord : TEXCOORD2,
            float3 OriginalNormal : TEXCOORD3, out float2 Finish : SV_Target1,
            out float3 NormalTS : SV_Target2) : SV_Target0
{
""" + code + "\n}\n"
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / 'Garage.hlsl'
        path.write_text(wrapper, encoding='utf-8')
        subprocess.run([dxc, '-T', 'ps_6_6', '-E', 'main', '-WX', str(path),
                        '-Fo', str(path.with_suffix('.dxil'))], check=True)
    print('Garage ps_6_6 OK (isolated Custom node)')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dxc', help='Путь к DirectX Shader Compiler')
    parser.add_argument('--source', type=Path, help='Восстановленная папка Content/PosadkaData')
    args = parser.parse_args()
    source, textures = inputs(args.source)
    if args.dxc:
        shader(source, textures, args.dxc)
