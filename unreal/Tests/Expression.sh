#!/usr/bin/env bash
# Run in unreal/ after Prepare.ps1. The first two directories may be the same.
set -euo pipefail
data=${1:?Usage: bash Tests/Expression.sh DATA UTUG_DATA OUTPUT}
utug=$2
out=$3
mkdir -p "$out"
read -ra flags <<< "${FLAGS:--O2}"
rigs=("$utug/runtime/utug.rig" "$data/runtime/hero.rig")
for test in Expression SpokenClues UtugTongue FacePatch BrowPatch LipMotion EmotionFrame WalkTalk Handoff; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${flags[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
    case $test in
        Expression|SpokenClues|WalkTalk|Handoff) "$out/$test" > "$out/$test.csv" ;;
        UtugTongue) "$out/$test" "${rigs[0]}" > "$out/$test.csv" ;;
        EmotionFrame)
            for role in utug hero; do
                rig=${rigs[0]}
                if [[ $role == hero ]]; then rig=${rigs[1]}; fi
                for frame in 0 23 38 79 96; do
                    "$out/$test" "$rig" "$role" take "$out/frame.bin" "$data/runtime/hero.gait" <<< "$frame"
                done
                for t in 1.2 2.5 2.9 3.8 4.7 5.4 5.9; do
                    "$out/$test" "$rig" "$role" shop-treat "$out/frame.bin" <<< "$t"
                done
                for t in 1.1 1.8 3.6 5.2 5.99; do
                    "$out/$test" "$rig" "$role" garage-jack "$out/frame.bin" <<< "$t"
                done
                # На 5,99 с сверяем всю позу с игровым покоем. В исходной сетке
                # Утюга улыбка, которую снимает PosadkaFace::Patch.
                "$out/$test" "$rig" "$role" neutral "$out/neutral.bin"
                cmp "$out/frame.bin" "$out/neutral.bin"
                for t in 1 1.65 2.5 4 5.3 5.99; do
                    "$out/$test" "$rig" "$role" station-ticket "$out/frame.bin" <<< "$t"
                done
                cmp "$out/frame.bin" "$out/neutral.bin"
                for t in 1 3.5 4.8 5.5 5.99; do
                    "$out/$test" "$rig" "$role" bridge-catch "$out/frame.bin" <<< "$t"
                done
                cmp "$out/frame.bin" "$out/neutral.bin"
                for pose in before neutral smile concern line; do
                    "$out/$test" "$rig" "$role" "$pose" "$out/frame.bin"
                done
            done > "$out/$test.csv" ;;
        *) "$out/$test" "${rigs[@]}" > "$out/$test.csv" ;;
    esac
    echo "$test OK"
done
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${flags[@]}" -UNDEBUG \
    Tests/RoadFace.cpp Source/Posadka35/PosadkaRoadFace.cpp -o "$out/RoadFace"
"$out/RoadFace" > "$out/RoadFace.csv"
"$out/RoadFace" "$out/Impact.csv" > /dev/null
echo "RoadFace OK"
bash Tests/FaceStage/run.sh "${rigs[1]}" "${rigs[0]}" "$data/runtime/hero.gait" "$out/actor"
bash Tests/ReunionAdapter/run.sh "$out/meet"
