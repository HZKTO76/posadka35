#!/usr/bin/env bash
# Run from unreal/. No game build or save profile required.
set -euo pipefail
out=${1:?Usage: bash Tests/Chapters.sh OUTPUT}
mkdir -p "$out"
src=Source/Posadka35
sed '/^struct Avatar/,$d' Tests/DuoSave/Mimic.h > "$out/ChapterFileMock.h"
sed '/^#include/d' "$src/PosadkaChapterMode.cpp" "$src/PosadkaCafeMode.cpp" "$src/PosadkaDebtMode.cpp" "$src/PosadkaFreightMode.cpp" "$src/PosadkaDitchMode.cpp" "$src/PosadkaGateMode.cpp" "$src/PosadkaBoxMode.cpp" "$src/PosadkaGarageTakeMode.cpp" "$src/PosadkaRowMode.cpp" "$src/PosadkaRiverMode.cpp" "$src/PosadkaBeatMode.cpp" "$src/PosadkaSmokeMode.cpp" "$src/PosadkaWardMode.cpp" "$src/PosadkaWestMode.cpp" "$src/PosadkaStarletMode.cpp" "$src/PosadkaBulletinMode.cpp" "$src/PosadkaShiftMode.cpp" "$src/PosadkaBillMode.cpp" "$src/PosadkaDawnMode.cpp" "$src/PosadkaStepsMode.cpp" "$src/PosadkaDelightsMode.cpp" "$src/PosadkaFairMode.cpp" "$src/PosadkaFamiliarMode.cpp" "$src/PosadkaCheckoutMode.cpp" "$src/PosadkaHomeMode.cpp" "$src/PosadkaDeliveryMode.cpp" "$src/PosadkaSpotMode.cpp" "$src/PosadkaWarmMode.cpp" "$src/PosadkaMarketMode.cpp" "$src/PosadkaAppraisalMode.cpp" "$src/PosadkaProofMode.cpp" "$src/PosadkaDuetMode.cpp" "$src/PosadkaLetterMode.cpp" "$src/PosadkaWallMode.cpp" "$src/PosadkaLatchMode.cpp" "$src/PosadkaSpareMode.cpp" "$src/PosadkaSidingMode.cpp" "$src/PosadkaConvoyMode.cpp" "$src/PosadkaOpenAirMode.cpp" "$src/PosadkaContractMode.cpp" "$src/PosadkaWindowMode.cpp" "$src/PosadkaStudioMode.cpp" "$src/PosadkaAdvanceMode.cpp" "$src/PosadkaBankYardMode.cpp" "$src/PosadkaBusStopMode.cpp" "$src/PosadkaCourtesyMode.cpp" "$src/PosadkaBraceMode.cpp" "$src/PosadkaEightMode.cpp" "$src/PosadkaEscapeMode.cpp" "$src/PosadkaFundMode.cpp" "$src/PosadkaCylinderMode.cpp" "$src/PosadkaTourMode.cpp" "$src/PosadkaSoloMode.cpp" "$src/PosadkaMeetMode.cpp" "$src/PosadkaMidnightMode.cpp" "$src/PosadkaRelayMode.cpp" "$src/PosadkaCargoMode.cpp" "$src/PosadkaPierMode.cpp" "$src/PosadkaSilenceMode.cpp" "$src/PosadkaGiftMode.cpp" "$src/PosadkaWharfMode.cpp" "$src/PosadkaSummitMode.cpp" "$src/PosadkaTermsMode.cpp" "$src/PosadkaClashMode.cpp" "$src/PosadkaDeskMode.cpp" "$src/PosadkaPardonMode.cpp" "$src/PosadkaLandingMode.cpp" "$src/PosadkaRotorMode.cpp" "$src/PosadkaRoccoMode.cpp" "$src/PosadkaRoofMode.cpp" "$src/PosadkaGraceMode.cpp" "$src/PosadkaPriceMode.cpp" "$src/PosadkaReelMode.cpp" "$src/PosadkaLineMode.cpp" "$src/PosadkaHaltMode.cpp" "$src/PosadkaSpoolMode.cpp" "$src/PosadkaLotMode.cpp" "$src/PosadkaBackwaterMode.cpp" "$src/PosadkaApronMode.cpp" "$src/PosadkaAirliftMode.cpp" "$src/PosadkaLeftMode.cpp" "$src/PosadkaScoreMode.cpp" "$src/PosadkaHeirMode.cpp" "$src/PosadkaCinemaMode.cpp" "$src/PosadkaSuiteMode.cpp" > "$out/LiveChapterMode.inl"
sed -n '/^bool APosadkaMode::TickDuo()/,/^}/p' "$src/PosadkaDuo.cpp" >> "$out/LiveChapterMode.inl"
sed '/^#include/d' "$src/PosadkaChapterProbe.cpp" >> "$out/LiveChapterMode.inl"
if [[ ${2:-} == --extract ]]; then exit 0; fi
read -ra opts <<< "${FLAGS:--O2}"
for name in ChapterEnding ChapterRun ChapterSound HotelTiming CylinderTiming ScorePaths LifebuoyContact OfferEndings ChapterMode; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        -I"$out" -I"$src" "Tests/$name.cpp" -o "$out/$name"
    if [[ $name == ChapterMode ]]; then
        profile=$(mktemp -d "$out/profile.XXXXXXXX")
        "$out/$name" "$profile"
        cp "$profile/signal-keys.csv" "$profile/voice-trip.csv" "$profile/voice-playout.csv" "$profile/midnight-runs.csv" "$profile/relay-runs.csv" "$profile/cargo-runs.csv" "$profile/backwater-runs.csv" "$profile/pier-runs.csv" "$profile/silence-runs.csv" "$profile/spool-runs.csv" "$profile/reply-runs.csv" "$profile/offer-choices.csv" "$profile/offer-replay.csv" "$profile/gift-runs.csv" "$profile/wharf-runs.csv" "$profile/desk-runs.csv" "$profile/finale-input.csv" "$profile/bend.csv" "$profile/clash.csv" "$profile/terms.csv" "$profile/summit.csv" "$profile/disc.csv" "$profile/pardon-runs.csv" "$profile/landing-runs.csv" "$profile/rotor-runs.csv" "$profile/rocco-runs.csv" "$profile/roof-runs.csv" "$profile/grace-runs.csv" "$profile/price-runs.csv" "$profile/reel-runs.csv" "$profile/line-runs.csv" "$profile/halt-runs.csv" "$profile/lot-runs.csv" "$profile/apron-runs.csv" "$profile/lifebuoy-runs.csv" "$profile/playout.csv" "$out/"
        cp "$profile/wharf-trip.csv" "$profile/cinema-trip.csv" "$profile/hotel-trip.csv" "$profile/bank-trip.csv" "$profile/advance-trip.csv" "$profile/studio-trip.csv" "$profile/openair-trip.csv" "$profile/latch-trip.csv" "$profile/letter-trip.csv" "$profile/warm-trip.csv" "$profile/spot-trip.csv" "$profile/home-route.csv" "$profile/dawn-journey.csv" "$profile/motel-journey.csv" "$profile/clinic-journey.csv" "$profile/bus-route.csv" "$profile/river-frames.csv" "$profile/beat-runs.csv" "$profile/smoke-runs.csv" "$profile/ward-runs.csv" "$profile/west-runs.csv" "$profile/starlet-runs.csv" "$profile/bulletin-runs.csv" "$profile/shift-runs.csv" "$profile/bill-runs.csv" "$profile/dawn-runs.csv" "$profile/steps-runs.csv" "$profile/delights-runs.csv" "$profile/fair-runs.csv" "$profile/familiar-runs.csv" "$profile/familiar-call.csv" "$profile/checkout-runs.csv" "$profile/home-runs.csv" "$profile/delivery-runs.csv" "$profile/spot-runs.csv" "$profile/warm-runs.csv" "$profile/market-runs.csv" "$profile/appraisal-runs.csv" "$profile/proof-runs.csv" "$profile/duet-runs.csv" "$profile/letter-runs.csv" "$profile/wall-runs.csv" "$profile/latch-runs.csv" "$profile/spare-runs.csv" "$profile/siding-runs.csv" "$profile/convoy-runs.csv" "$profile/openair-runs.csv" "$profile/contract-runs.csv" "$profile/window-runs.csv" "$profile/studio-runs.csv" "$profile/advance-runs.csv" "$profile/bankyard-runs.csv" "$profile/busstop-runs.csv" "$profile/courtesy-runs.csv" "$profile/brace-runs.csv" "$profile/eight-runs.csv" "$profile/escape-runs.csv" "$profile/fund-runs.csv" "$profile/cylinder-runs.csv" "$profile/tour-runs.csv" "$profile/solo-runs.csv" "$profile/heir-runs.csv" "$profile/meet-runs.csv" "$profile/left-runs.csv" "$profile/airlift-runs.csv" "$profile/score-runs.csv" "$profile/cinema-runs.csv" "$profile/suite-runs.csv" "$out/"
        if [[ -f "$profile/beat-trip.csv" ]]; then cp "$profile/beat-trip.csv" "$out/"; fi
    elif [[ $name == ChapterSound ]]; then
        "$out/$name" "$out/Left.pcm" > "$out/$name.csv"
    else
        "$out/$name" > "$out/$name.csv"
    fi
done
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -I"$src" Tests/ChapterBook.cpp -o "$out/ChapterBook"
"$out/ChapterBook" > "$out/Missions.md"
cmp "$out/Missions.md" Docs/Handoff/Chapters/Missions.md
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" Tests/LeftSignals.cpp "$src/PosadkaMaster.cpp" -o "$out/LeftSignals"
"$out/LeftSignals" > "$out/left-signals.csv"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" Tests/CinemaTiming.cpp -o "$out/CinemaTiming"
"$out/CinemaTiming" > "$out/cinema-timing.csv"
for name in AirfieldTiming HangarTiming SilenceChoice SignalTiming SecondSeatTiming; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        -I"$src" "Tests/$name.cpp" -o "$out/$name"
    "$out/$name" > "$out/$name.csv"
done
bash Tests/ChapterHud.sh "$out/hud"
bash Tests/DuoSave/run.sh "$out/duo"
python3 -B Tests/FirstHud.py --check
