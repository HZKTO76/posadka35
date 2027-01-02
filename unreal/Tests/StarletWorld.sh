#!/usr/bin/env bash
# Из unreal/. Проверка сцены мотеля с реальными данными и заглушками объектов UE.
set -euo pipefail
out=${1:?Usage: bash Tests/StarletWorld.sh output-directory [--delights|--spot|--warm|--market|--appraisal|--proof|--duet|--letter|--wall|--latch|--spare|--openair|--contract|--window|--studio|--advance|--summit|--terms|--clash|--desk|--pardon|--landing|--rotor|--rocco|--roof|--grace|--price|--wharf|--gift|--reel|--halt|--spool|--lot|--silence|--pier|--backwater|--apron|--cargo|--relay|--midnight|--airlift|--left|--meet|--score|--heir|--cinema|--solo|--tour|--suite|--fund|--eight|--brace|--courtesy|--busstop]}
src=Source/Posadka35
if [[ "$#" -gt 2 || ("$#" -eq 2 && "$2" != --delights && "$2" != --spot && "$2" != --warm && "$2" != --market && "$2" != --appraisal && "$2" != --proof && "$2" != --duet && "$2" != --letter && "$2" != --wall && "$2" != --latch && "$2" != --spare && "$2" != --openair && "$2" != --contract && "$2" != --window && "$2" != --studio && "$2" != --advance && "$2" != --summit && "$2" != --terms && "$2" != --clash && "$2" != --desk && "$2" != --pardon && "$2" != --landing && "$2" != --rotor && "$2" != --rocco && "$2" != --roof && "$2" != --grace && "$2" != --price && "$2" != --wharf && "$2" != --gift && "$2" != --reel && "$2" != --halt && "$2" != --spool && "$2" != --lot && "$2" != --silence && "$2" != --pier && "$2" != --backwater && "$2" != --apron && "$2" != --cargo && "$2" != --relay && "$2" != --midnight && "$2" != --airlift && "$2" != --left && "$2" != --meet && "$2" != --score && "$2" != --heir && "$2" != --cinema && "$2" != --solo && "$2" != --tour && "$2" != --suite && "$2" != --fund && "$2" != --eight && "$2" != --brace && "$2" != --courtesy && "$2" != --busstop) ]]; then exit 2; fi
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaSpotLocal.cpp" "$src/PosadkaSpotCars.cpp" "$src/PosadkaStarletWorld.cpp" "$src/PosadkaTermsWorld.cpp" "$src/PosadkaClashWorld.cpp" > "$out/StarletWorld.inl"
sed -n '/^bool APosadkaMode::LotSetReady()/,/^}/p' "$src/PosadkaChapterProbe.cpp" >> "$out/StarletWorld.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/StarletWorld.cpp -o "$out/StarletWorld"
if [[ "$#" -eq 1 ]]; then
    "$out/StarletWorld" | tee "$out/starlet-world.csv"
    "$out/StarletWorld" --dawn | tee "$out/dawn-world.csv"
    "$out/StarletWorld" --home | tee "$out/home-world.csv"
    "$out/StarletWorld" --checkout | tee "$out/checkout-world.csv"
    "$out/StarletWorld" --steps | tee "$out/steps-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --spot ]]; then
    "$out/StarletWorld" --spot | tee "$out/spot-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --delights ]]; then
    "$out/StarletWorld" --delights | tee "$out/delights-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --warm ]]; then
    "$out/StarletWorld" --warm | tee "$out/warm-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --market ]]; then
    "$out/StarletWorld" --market | tee "$out/market-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --appraisal ]]; then
    "$out/StarletWorld" --appraisal | tee "$out/appraisal-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --proof ]]; then
    "$out/StarletWorld" --proof | tee "$out/proof-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --duet ]]; then
    "$out/StarletWorld" --duet | tee "$out/duet-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --letter ]]; then
    "$out/StarletWorld" --letter | tee "$out/letter-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --wall ]]; then
    "$out/StarletWorld" --wall | tee "$out/wall-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --latch ]]; then
    "$out/StarletWorld" --latch | tee "$out/latch-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --spare ]]; then
    "$out/StarletWorld" --spare | tee "$out/spare-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --openair ]]; then
    "$out/StarletWorld" --openair | tee "$out/openair-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --contract ]]; then
    "$out/StarletWorld" --contract | tee "$out/contract-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --window ]]; then
    "$out/StarletWorld" --window | tee "$out/window-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --studio ]]; then
    "$out/StarletWorld" --studio | tee "$out/studio-world.csv"
fi

if [[ "$#" -eq 1 || "$2" == --advance ]]; then
    "$out/StarletWorld" --advance | tee "$out/advance-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --summit ]]; then
    "$out/StarletWorld" --summit | tee "$out/summit-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --terms ]]; then
    "$out/StarletWorld" --terms | tee "$out/terms-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --clash ]]; then
    "$out/StarletWorld" --clash | tee "$out/clash-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --desk ]]; then
    "$out/StarletWorld" --desk | tee "$out/desk-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --pardon ]]; then
    "$out/StarletWorld" --pardon | tee "$out/pardon-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --landing ]]; then
    "$out/StarletWorld" --landing | tee "$out/landing-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --rotor ]]; then
    "$out/StarletWorld" --rotor | tee "$out/rotor-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --rocco ]]; then
    "$out/StarletWorld" --rocco | tee "$out/rocco-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --roof ]]; then
    "$out/StarletWorld" --roof | tee "$out/roof-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --grace ]]; then
    "$out/StarletWorld" --grace | tee "$out/grace-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --price ]]; then
    "$out/StarletWorld" --price | tee "$out/price-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --wharf ]]; then
    "$out/StarletWorld" --wharf | tee "$out/wharf-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --gift ]]; then
    "$out/StarletWorld" --gift | tee "$out/gift-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --reel ]]; then
    "$out/StarletWorld" --reel | tee "$out/reel-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --halt ]]; then
    "$out/StarletWorld" --halt | tee "$out/halt-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --spool ]]; then
    "$out/StarletWorld" --spool | tee "$out/spool-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --lot ]]; then
    "$out/StarletWorld" --lot | tee "$out/lot-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --silence ]]; then
    "$out/StarletWorld" --silence | tee "$out/silence-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --pier ]]; then
    "$out/StarletWorld" --pier | tee "$out/pier-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --backwater ]]; then
    "$out/StarletWorld" --backwater | tee "$out/backwater-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --apron ]]; then
    "$out/StarletWorld" --apron | tee "$out/apron-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --cargo ]]; then
    "$out/StarletWorld" --cargo | tee "$out/cargo-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --relay ]]; then
    "$out/StarletWorld" --relay | tee "$out/relay-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --midnight ]]; then
    "$out/StarletWorld" --midnight | tee "$out/midnight-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --airlift ]]; then
    "$out/StarletWorld" --airlift | tee "$out/airlift-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --left ]]; then
    "$out/StarletWorld" --left | tee "$out/left-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --meet ]]; then
    "$out/StarletWorld" --meet | tee "$out/meet-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --score ]]; then
    "$out/StarletWorld" --score | tee "$out/score-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --heir ]]; then
    "$out/StarletWorld" --heir | tee "$out/heir-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --cinema ]]; then
    "$out/StarletWorld" --cinema | tee "$out/cinema-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --solo ]]; then
    "$out/StarletWorld" --solo | tee "$out/solo-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --tour ]]; then
    "$out/StarletWorld" --tour | tee "$out/tour-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --suite ]]; then
    "$out/StarletWorld" --suite | tee "$out/suite-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --fund ]]; then
    "$out/StarletWorld" --fund | tee "$out/fund-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --busstop ]]; then
    "$out/StarletWorld" --busstop | tee "$out/busstop-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --courtesy ]]; then
    "$out/StarletWorld" --courtesy | tee "$out/courtesy-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --brace ]]; then
    "$out/StarletWorld" --brace | tee "$out/brace-world.csv"
fi
if [[ "$#" -eq 1 || "$2" == --eight ]]; then
    "$out/StarletWorld" --eight | tee "$out/eight-world.csv"
fi
