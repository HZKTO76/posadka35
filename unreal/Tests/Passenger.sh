#!/usr/bin/env bash
# From unreal/. Supply prepared PosadkaData, utug.rig root and Coachwork torp 3 panels.
set -euo pipefail
out=${1:?usage: Passenger.sh out data utug panels [wardrobe_data]}
data=$2
utug=$3
panels=$4
src=Source/Posadka35
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
awk '/^    const auto ShowPrint=/{on=1} on&&/^    const bool bWarning=/{exit} on{print}' "$src/PosadkaHud.cpp" >"$out/Framed.inl"
for test in Confrontation HudFramed Handset PhoneContact PassengerClearance PassengerFrame StoryLens StoryLines StationGesture StationDriver StationExchange StationArms SteeringGrip SteeringTransfer SteeringFeed OneHand ThumbGrip StationLeverCue StationLeverJoints; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
        -I"$out" -I"$src" "Tests/$test.cpp" -o "$out/$test"
done
"$out/Confrontation"
"$out/HudFramed" > "$out/Layout.csv"
"$out/Handset" "$out/phone.p35"
"$out/PassengerClearance" "$data" "$utug" "$panels" > "$out/Clearance.csv"
"$out/PassengerClearance" "$data" "$utug" "$panels" --close > "$out/Close.csv"
"$out/PassengerClearance" "$data" "$utug" "$panels" --insert > "$out/Insert.csv"
"$out/PhoneContact" "$data" "$utug" > "$out/PhoneContact.csv"
"$out/PhoneContact" "$data" "$utug" --aim > "$out/Thumbs.csv"
"$out/StationGesture" "$data" "$utug" > "$out/StationGesture.csv"
"$out/StationLeverCue" > "$out/StationLeverCue.csv"
"$out/StationLeverJoints" "$data/runtime/hero.gait" > "$out/StationLeverJoints.csv"
"$out/StationLeverJoints" "$data/runtime/hero.gait" --transfer > "$out/StationTransferJoints.csv"
"$out/StationDriver" > "$out/StationDriver.csv"
"$out/StationExchange" > "$out/StationExchange.csv"
"$out/SteeringGrip" "$data" "$utug" 4 > "$out/SteeringGrip.csv"
"$out/SteeringTransfer" "$data/runtime/hero.gait" > "$out/SteeringTransfer.csv"
"$out/SteeringFeed" "$data/runtime/hero.gait" > "$out/SteeringFeed.csv"
"$out/OneHand" "$data/runtime/hero.gait" > "$out/OneHand.csv"
"$out/ThumbGrip" "$data" "$utug" > "$out/ThumbGrip.csv"
for mode in transfer rapid; do
    "$out/SteeringGrip" "$data" "$utug" 2 --"$mode" > "$out/SteeringGrip-$mode.csv"
done
"$out/StationArms" "$data" "$utug" "$panels" > "$out/StationArms.csv"
"$out/StationArms" "$data" "$utug" "$panels" --reply > "$out/StationReply.csv"
if [[ -n ${5:-} ]]; then
    for slot in 1 2 3; do
        "$out/StationArms" "$data" "$utug" "$panels" "$5" "$slot" > "$out/StationArms-$slot.csv"
    done
fi
"$out/PassengerFrame" "$data" "$utug" "$out/poses"
"$out/StoryLens" > "$out/Camera.csv"
"$out/StoryLines"
bash Tests/Station.sh "$out" "$data" "$panels"
for test in StationRun StationTraffic; do
    "$out/$test" "$data/runtime/traffic.bin" --physical > "$out/$test-physical.csv"
done
python3 -B Tests/PassengerRays.py "$out" "$panels"
