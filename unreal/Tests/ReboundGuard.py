"""Compile the real presentation method with the PlaneProbe stand-in."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from PlaneProbe import extract


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitize', action='store_true')
    args = parser.parse_args()
    code = extract().split('template<class F> void Reject', 1)[0]
    code += Path(__file__).with_suffix('.inl').read_text()
    extra = ['-O1', '-no-pie', '-fsanitize=address,undefined', '-fno-sanitize-recover=all'] if args.sanitize else ['-O2']
    with tempfile.TemporaryDirectory() as directory:
        cpp = Path(directory)/'rebound.cpp'
        cpp.write_text(code)
        exe = cpp.with_suffix('.exe')
        subprocess.run([os.getenv('CXX', 'g++'), '-std=c++20', '-Wall', '-Wextra', '-pedantic',
                        '-Wshadow', '-Werror', *extra, '-ITests', '-ISource/Posadka35',
                        '-ISource/PosadkaBake/Private', str(cpp), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
