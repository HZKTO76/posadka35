#!/usr/bin/env bash
# Из unreal/. Вынесены ровно та же вставка DrawMap и та же проверка
# передачи ключей, что используются в свободной поездке.
set -euo pipefail
out=${1:?Usage: bash Tests/DawnDirections.sh output-directory}
src=Source/Posadka35
case ${2:-Dawn} in
    Dawn) mission=Dawn; report=dawn ;;
    Market) mission=Market; report=market ;;
    Proof) mission=Proof; report=proof ;;
    Duet) mission=Duet; report=duet ;;
    Line) mission=Line; report=line ;;
    Escape) mission=Escape; report=escape ;;
    Eight) mission=Eight; report=eight ;;
    Brace) mission=Brace; report=brace ;;
    Courtesy) mission=Courtesy; report=courtesy ;;
    BusStop) mission=BusStop; report=busstop ;;
    BankYard) mission=BankYard; report=bankyard ;;
    Cylinder) mission=Cylinder; report=cylinder ;;
    Meet) mission=Meet; report=meet ;;
    Pier) mission=Pier; report=pier ;;
    Summit) mission=Summit; report=summit ;;
    Clash) mission=Clash; report=clash ;;
    Desk) mission=Desk; report=desk ;;
    Pardon) mission=Pardon; report=pardon ;;
    Landing) mission=Landing; report=landing ;;
    Rotor) mission=Rotor; report=rotor ;;
    Rocco) mission=Rocco; report=rocco ;;
    Roof) mission=Roof; report=roof ;;
    Grace) mission=Grace; report=grace ;;
    Price) mission=Price; report=price ;;
    Wharf) mission=Wharf; report=wharf ;;
    Gift) mission=Gift; report=gift ;;
    Reel) mission=Reel; report=reel ;;
    Halt) mission=Halt; report=halt ;;
    Spool) mission=Spool; report=spool ;;
    Lot) mission=Lot; report=lot ;;
    Silence) mission=Silence; report=silence ;;
    Backwater) mission=Backwater; report=backwater ;;
    Apron) mission=Apron; report=apron ;;
    Cargo) mission=Cargo; report=cargo ;;
    Relay) mission=Relay; report=relay ;;
    Midnight) mission=Midnight; report=midnight ;;
    Airlift) mission=Airlift; report=airlift ;;
    Left) mission=Left; report=left ;;
    Score) mission=Score; report=score ;;
    Heir) mission=Heir; report=heir ;;
    Cinema) mission=Cinema; report=cinema ;;
    Solo) mission=Solo; report=solo ;;
    Tour) mission=Tour; report=tour ;;
    Suite) mission=Suite; report=suite ;;
    Fund) mission=Fund; report=fund ;;
    Advance) mission=Advance; report=advance ;;
    Studio) mission=Studio; report=studio ;;
    Window) mission=Window; report=window ;;
    Contract) mission=Contract; report=contract ;;
    OpenAir) mission=OpenAir; report=openair ;;
    Convoy) mission=Convoy; report=convoy ;;
    Siding) mission=Siding; report=siding ;;
    Spare) mission=Spare; report=spare ;;
    Latch) mission=Latch; report=latch ;;
    Wall) mission=Wall; report=wall ;;
    Letter) mission=Letter; report=letter ;;
    Appraisal) mission=Appraisal; report=appraisal ;;
    Warm) mission=Warm; report=warm ;;
    Spot) mission=Spot; report=spot ;;
    Delivery) mission=Delivery; report=delivery ;;
    Home) mission=Home; report=home ;;
    Checkout) mission=Checkout; report=checkout ;;
    Fair) mission=Fair; report=fair ;;
    Familiar) mission=Familiar; report=familiar ;;
    *) exit 2 ;;
esac
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaDawnHud.cpp" > "$out/DawnHud.inl"
if [[ "$mission" != Dawn ]]; then
    sed '/^#include/d' "$src/Posadka${mission}Hud.cpp" > "$out/${mission}Hud.inl"
fi
if [[ "$mission" == Duet ]]; then
    sed '/^#include/d' "$src/PosadkaLetterHud.cpp" > "$out/LetterHud.inl"
fi
sed -n '/^bool APosadkaMode::CanPassKey()/,/^}$/p; /^bool APosadkaMode::AtRestForKey()/,/^}$/p' "$src/PosadkaDuo.cpp" > "$out/LiveDawnDrive.inl"
sed '/^#include/d' "$src/PosadkaDawnMode.cpp" >> "$out/LiveDawnDrive.inl"
sed -n '/^FVector2D EastSouth(/,/^}$/p' "$src/PosadkaHud.cpp" > "$out/DawnAxes.inl"
sed -n '/^    const float Right = W-338/p
/^    const FVector2D Extent = Bounds.GetSize()/,/^    auto Project = /p
/^    if (Mode.bChapters .*Mode.Fair.Active() || Mode.Motel.Trip.Route ||/,/^    }$/p' "$src/PosadkaHud.cpp" > "$out/DawnMap.inl"
sed -n '/^#define TEXT/,/^}$/p' Tests/ChapterHud.cpp > "$out/DawnText.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" "Tests/${mission}Directions.cpp" -o "$out/${mission}Directions"
"$out/${mission}Directions" | tee "$out/${report}-directions.csv"
