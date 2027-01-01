#!/usr/bin/env bash
# Из unreal/ после подготовки P35H и P35G. В старой ревизии нужны только заголовки.
set -euo pipefail
out=${1:?bash Tests/Footroll.sh results [PosadkaData [UtugData [--video]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
rev=a134e9c899398bd3e7d9522ee352809a9f989966
mkdir -p "$out/$rev"
git -C .. archive "$rev:unreal/Source/Posadka35" -- '*.h' '*.inl' | tar -xf - -C "$out/$rev"
cc=("${CXX:-c++}" -std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
for version in before after; do
    includes=(-I Source/Posadka35)
    flags=()
    if [[ "$version" == before ]]; then
        includes=(-I "$out/$rev" -DP35_ORIGINAL_SOLES)
        flags=(--baseline)
    fi
    for test in VaultStep VaultPlant RushStride VaultClip; do
        "${cc[@]}" "${includes[@]}" "Tests/$test.cpp" -o "$out/$test"
        if [[ "$test" == VaultClip ]]; then
            "$out/$test" "$data" "$utug" "$out/$version.bin" > "$out/ankle-$version.csv"
        else
            "$out/$test" "$data" "$utug" "${flags[@]}" > "$out/$test-$version.csv"
        fi
        echo "$version $test OK"
    done
done
"${cc[@]}" -I Source/Posadka35 Tests/SoleBinding.cpp -o "$out/SoleBinding"
"$out/SoleBinding" "$data" "$utug" > "$out/SoleBinding.csv"
if [[ ${4:-} == --video ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    "${P35_BPY:-python3}" Tests/VaultFootView.py "$utug" "$out"
fi
