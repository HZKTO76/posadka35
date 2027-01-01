"""Амплитуда челюсти Утюга и Царёва в «На спор» из чистых дорожек Keys."""
import argparse
from array import array
from math import sqrt
from pathlib import Path
import sys


def curves(folder):
    text = ['// Tests/EncoreSpeech.py · Один отсчёт раскрытия челюсти каждые 40 мс.']
    for role, number, name in (('tsarev', 1, 'Bet'), ('utug', 1, 'Reply'), ('tsarev', 2, 'Ring'),
                               ('tsarev', 3, 'Both'), ('tsarev', 4, 'Alone')):
        pcm = array('h')
        pcm.frombytes((folder/f'keys_bet_{role}_{number:02}.pcm').read_bytes())
        if sys.byteorder != 'little':
            pcm.byteswap()
        # Среднеквадратический уровень в 50-мс окне. Отсекаем шум в паузах.
        def level(center):
            block = pcm[center-600:center+600]
            return sqrt(sum(x*x for x in block)/len(block))
        levels = [level(i) for i in range(960, len(pcm), 960)]
        if not levels or max(levels) < 1:
            raise ValueError(name)
        top = max(levels)
        points = [0] + [round(211*max(0., (x/top-.04)/.96)**.61) for x in levels] + [0]
        text.append(f'inline constexpr unsigned char {name}[]={{')
        for i in range(0, len(points), 20):
            text.append('    ' + ','.join(map(str, points[i:i+20])) + ',')
        text.append('};')
    return '\n'.join(text)+'\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, nargs='?', default=Path('Content/PosadkaStory/Voices/Keys'))
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    target = Path(__file__).resolve().parents[1]/'Source/Posadka35/PosadkaEncoreJaw.inl'
    expected = curves(args.folder)
    if args.write:
        target.write_text(expected, encoding='utf-8')
    elif expected != target.read_text(encoding='utf-8'):
        raise SystemExit('Записи изменились. Проверить длительность и пересобрать кривые с --write')
    print('Encore · 5 PCM, 24 kHz OK')
