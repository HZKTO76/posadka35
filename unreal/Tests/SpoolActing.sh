#!/usr/bin/env bash
# Из unreal/. Сравнить с последним кадром до этой серии. Для Blender задать VIEWS=1 и BPY.
set -euo pipefail
data=${1:?Content/PosadkaData}
out=${2:?Saved/SpoolActing}
utug=${3:-$data}
base=7b2a11e8badc2665854399142cdfc2c23fd92897
src=Source/Posadka35
mkdir -p "$out"
old=$(mktemp -d "$out/base.XXXXXXXX")
for stem in Spool{Stage,Run,Props,Set,Cues} Halt{Stage,Body,Set,Props,Run,Cues} Pardon{Pose,Stage,Scene}; do
    h="Posadka$stem.h"
    git show "$base:unreal/$src/$h" > "$old/$h"
done
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG)
for rev in before after; do
    extra=()
    if [[ $rev == before ]]; then extra=(-DP35_ACTING_BASELINE -I"$old"); fi
    mkdir -p "$out/$rev"
    for test in SpoolTouch HaltReturn HaltTicket PardonRig; do
        exe="$out/$rev/$test"
        "${cc[@]}" "${extra[@]}" -I"$src" "Tests/$test.cpp" -o "$exe"
        case "$test" in
            HaltTicket) "$exe" > "$exe.csv" ;;
            PardonRig)
                "$exe" "$data" "$utug" > "$exe.txt"
                "$exe" "$data" "$utug" --skip > "$out/$rev/PardonSkip.txt"
                ;;
            *) "$exe" "$data" "$utug" > "$exe.csv" ;;
        esac
    done
done
if [[ ${VIEWS:-0} == 1 ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:${PYTHONPATH:-}"
    for view in SpoolTap HaltMotion HaltTicket PardonMotion; do
        args=()
        if [[ $view == SpoolTap ]]; then args=("$utug" "$out/SpoolTap.mp4" --stills)
        elif [[ $view == HaltTicket ]]; then args=("$out/Ticket.jpg")
        else args=("$out/${view%Motion}.jpg")
        fi
        before="$out/before/${view}View"
        after="$out/after/${view}View"
        "${cc[@]}" -I"$old" -I"$src" "Tests/${view}View.cpp" -o "$before"
        "${cc[@]}" -I"$src" "Tests/${view}View.cpp" -o "$after"
        "${BPY:-python3}" -B "Tests/${view}View.py" "$before" "$after" "$data" "${args[@]}"
    done
fi
