#!/usr/bin/env bash
# From unreal/ after Prepare: bash Tests/FaceStage/run.sh Content/PosadkaData/runtime/{hero.rig,utug.rig,hero.gait} /tmp/face Content/PosadkaData
# The optional fifth argument supplies the two actual costumes used at the gate.
set -euo pipefail
src=Source/Posadka35
out=${4:?expected hero.rig utug.rig hero.gait output_dir}
mkdir -p "$out"
sed '/^#/d' "$src/PosadkaRigStreams.h" > "$out/Streams.inl"
sed -En '/^struct FPosadkaHeroPose$/,/^};/p
    /^float UPosadkaHero::DoorMotion\(/,/^}/p
    /^bool UPosadkaHero::(Ready|HasRole|HasCaptain|RebuildAvatar|Photograph|ForEncore)\(/,/^}/p
    /^PosadkaLocomotion::(Root|Floor) UPosadkaHero::(FootOrigin|GroundAt)\(/,/^}/p
    /^void UPosadkaHero::(Advance|ShowForShot|PerformMoment|LookAtPartner|Drive|ForRecording|RecordTake|SpotterTake|RowTake|GateTake|UpdatePose)\(/,/^}/p' "${P35_HERO_CPP:-$src/PosadkaHero.cpp}" > "$out/Hero.inl"
read -ra flags <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${flags[@]}" -UNDEBUG -I"$out" -I"$src" "$(dirname "$0")/Mimic.cpp" -o "$out/stage"
"$out/stage" "$1" "$2" "$3" "${@:5}" | tee "$out/stage.csv"
