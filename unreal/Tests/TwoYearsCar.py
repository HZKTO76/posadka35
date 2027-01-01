"""№93. Припаркованная Читырка из №45 в готовой сцене RiverView, без сброса камеры."""
from math import radians
from pathlib import Path

from preview import Reader, point


def place(data: Path, folder: Path, marks: list):
    """После render() передать каталог SpotBrake --torp и девять меток TwoYears::Car в см и градусах."""
    if len(marks) != 9:
        raise ValueError('Ожидались кузов, четыре колеса и четыре тормоза')
    reader = Reader(data)
    keys = [str(folder.resolve() / 'spot_torp')]
    keys.extend('torp_wheel_' + side for side in ('fl', 'fr', 'rl', 'rr'))
    keys.extend(str(folder.resolve() / f'torp_brake_{i}') for i in range(4))
    return [reader.place(key, point((x, y, z)), -radians(yaw))
            for key, (x, y, z, yaw) in zip(keys, marks, strict=True)]
