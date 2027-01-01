"""Свести готовые дорожки сцены «На спор» и собрать короткий просмотр с субтитрами.
Из unreal/ после EncoreFoley --wav и EncoreVoice kept. Музыка и шумы реагируют
на речь, полный уровень между дублями. Звук игры проверяется отдельно в UE.
"""
import argparse
from pathlib import Path
import tempfile
from EncoreBoard import compact, info, run


def mix(foley, voices, output):
    if voices.stat().st_size != 16 * 48000 * 2 * 2:
        raise ValueError('Expected 16 seconds of raw stereo s16le at 48 kHz')
    bed = info(foley)['audio']
    if (foley.name != 'bet.wav' or abs(float(bed['duration']) - 16) > .001
            or bed['channels'] != 2 or bed['sample_rate'] != '48000'):
        raise ValueError('Expected bet.wav from EncoreFoley with the ring caught')
    run('-i', str(foley), '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(voices),
        '-filter_complex',
        "[0:a]volume='0.56+0.44*clip(min((t-9.4)/0.12,(14-t)/0.12),0,1)':eval=frame[bed];"
        "[1:a]volume=1.25[voice];[bed][voice]amix=inputs=2:normalize=0:duration=first,"
        "alimiter=limit=0.91:level=false:latency=1",
        '-ar', '48000', '-ac', '2', str(output))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('frames', 'foley', 'kept_raw', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out) as job:
        dest = Path(job)
        mix(args.foley, args.kept_raw, dest/'mix.wav')
        compact(args.frames, dest/'mix.wav', dest)
        (dest/'OnTheBet.mp4').replace(args.out/'OnTheBet.mp4')
