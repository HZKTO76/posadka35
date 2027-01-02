"""Сравнение №87. Вызов из unreal/ в RoccoLook.sh. Blender 4.3, без UE."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
from DeskStrikeView import prop, stream
from FaceStage.ReleaseView import studio
from HaltExitView import camera, pose
from preview import op, surface, Reader


def render(command, scene, props, lamps, folder, out):
    path = Path(folder).resolve() / "take.png"
    scene.render.filepath = str(path)
    encoder = ["ffmpeg", "-v", "error", "-y", "-f", "image2pipe", "-framerate", "15",
               "-vcodec", "png", "-i", "pipe:0", "-an", "-threads", "2",
               "-c:v", "libx264", "-crf", "13", "-pix_fmt", "yuv420p", out]
    with stream(command) as src, subprocess.Popen(encoder, stdin=subprocess.PIPE) as ff:
        for tick in range(72):
            index, lens = pose(src, scene, props, lamps, [])
            assert index == tick
            camera(scene, lens[:3], lens[3:6], lens[6])
            bpy.ops.render.render(write_still=True)
            ff.stdin.write(path.read_bytes())
            path.unlink()
    if ff.returncode:
        raise subprocess.CalledProcessError(ff.returncode, encoder)


def main(data, out):
    scene = studio(3, False)
    scene.render.resolution_x, scene.render.resolution_y = 420, 176
    scene.camera.data.clip_start = .01
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.cycles.max_bounces = 2
    scene.view_settings.exposure = .55
    for obj in list(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    ref = out / "before"
    count, lighting = map(int, subprocess.check_output([ref, "--counts"]).split())
    lamps = [op('Свет', bpy.data.lights.new('Лампа', 'POINT')) for _ in range(lighting)]
    material = surface(1, Reader(data).rows[1], data)
    props = []
    for i in range(count):
        name = f"P35M_{i}"
        prop([ref], i, name, material)
        props.append(scene.objects[name])
    with TemporaryDirectory(dir=out) as folder:
        for name in ("before", "after"):
            render([out/name], scene, props, lamps, folder, out/(name+".mp4"))
    def title(text, x, y, color, size=15):
        return f"drawtext=font=DejaVu Sans:text='{text}':x={x}:y={y}:fontcolor={color}:fontsize={size}"
    filters = ["[0:v][1:v]hstack,pad=840:236:0:30:color=0x101922",
               title("До", 12, 7, "0xF0D4A6"), title("После", 432, 7, "0xA2F3D7"),
               title("№87    /    Рокко", 675, 7, "white"),
               title("Граница реплики", 12, 214, "white")+":enable='lt(n,36)'",
               title("Опора лап", 12, 214, "white")+":enable='gte(n,36)'",
               title("½ скорости    /    Blender 4.3 Cycles вне UE", 456, 214, "0xD3E3F2")]
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", out/"before.mp4", "-i", out/"after.mp4",
                    "-filter_complex", ",".join(filters), "-c:v", "libx264", "-threads", "2",
                    "-pix_fmt", "yuv420p", "-crf", "19", "-movflags", "+faststart",
                    out/"Rocco.mp4"], check=True)


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
