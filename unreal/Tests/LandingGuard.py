"""Из unreal/ — python3 -B Tests/LandingGuard.py > Saved/LandingGuard.csv

Провокация потери проекции в последней позе до и в первой позе после
восстановления физической опоры. Подмена WorldStatic как в BankCapture.
"""
from pathlib import Path
import subprocess
import tempfile
import BankCapture


def main():
    code=BankCapture.source(Path('Source/Posadka35/PosadkaCar.cpp'))
    common=(BankCapture.HERE/'BankGuard.inl').read_text(encoding='utf-8')
    checks=Path(__file__).with_suffix('.inl').read_text(encoding='utf-8')
    code=code[:code.index('static void Capture(')]+common[:common.index('static void Geometry(')]
    with tempfile.TemporaryDirectory() as name:
        test=Path(name)/'LandingGuard.cpp'
        BankCapture.build(test,code+checks.replace('// GROUND',BankCapture.INIT))
        subprocess.run([str(test.with_suffix(''))],check=True)


if __name__=='__main__':
    main()
