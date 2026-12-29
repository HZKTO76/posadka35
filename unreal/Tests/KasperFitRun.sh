#!/usr/bin/env bash
# From unreal/. Build isolated P35H models without touching Content/PosadkaData.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/KasperFitTest
case ${1:-arms} in
    summary) mode=summary; views=(figure) ;;
    lower) mode=lower; views=(legs belt seat shoes heels standing) ;;
    upper) mode=upper; views=(figure turn chest collar cuff grip standing) ;;
    arms)  mode=arms; views=(wrist wristR grip elbow figure) ;;
    *) echo 'Usage: bash Tests/KasperFitRun.sh [lower|upper|arms|summary]' >&2; exit 2 ;;
esac
d=$d/$mode
rev=191fa718f2ac8b523dddda2f6ce7ef0c42e4ce04
if [[ $mode == arms ]]; then rev=e66f946208d57b132a0993240b3c32c4065ad59c; fi
mkdir -p "$d/src"
git archive "$rev" Content/Python/Kasper | tar -xf - -C "$d/src"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Kasper.cpp -o "$d/read"
for name in Before Finish; do
    path=Content/Python/Kasper
    if [[ $name == Before ]]; then path=$d/src/$path; fi
    python3 "$path/KasperBake.py" --out "$d/$name"
    "$d/read" "$d/$name/runtime/kasper.rig" "$d/$name"
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperFitPreview.py -- \
        "$d/$name" "$d/$name" "$d/${name}Frames" --views "${views[@]}"
done
python3 Tests/KasperBoard.py "$d/Before" "$d/Finish" "$d/Pairs" --fit "$mode"
