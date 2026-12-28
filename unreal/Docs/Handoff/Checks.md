# Автономные проверки снимка

Состояние кода `f3bc589`. Linux, C++20 с включёнными assert, PowerShell и Node. Ввод — восстановленная библиотека PosadkaData. В двух PowerShell-тестах использовались тестовые данные. Тест упаковки подменяет вызов внешнего сборщика. Реальная игра и кадры UE из этих проверок не получаются.

В чистой копии с архивами SourceData сначала восстановите данные через `pwsh -NoProfile -File unreal/RestoreData.ps1`. Команды из корня репозитория для Bash с доступным C++20, PowerShell и Node приведены ниже.

```bash
set -eu
out=$(mktemp -d)
data="$PWD/unreal/Content/PosadkaData"
pwsh -NoProfile -File unreal/Tests/BuildWindows.ps1
pwsh -NoProfile -File unreal/Tests/ShotReport.ps1
for test in TicoTail Tico TicoNose TicoApron ShotPlan Weather Style Panels BodyField Pair SoftFleet Coachwork; do
  c++ -std=c++20 -O1 -pipe -pthread "unreal/Tests/$test.cpp" -o "$out/$test"
  case "$test" in
    TicoTail|TicoApron|ShotPlan|Weather) "$out/$test" ;;
    Style) node tools/test/unreal-style.mjs "$out/$test" "$data" ;;
    Panels|Pair|SoftFleet) "$out/$test" "$data/runtime" ;;
    BodyField) "$out/$test" "$data/runtime/saray.soft" ;;
    *) "$out/$test" "$data" ;;
  esac
done
```

Для контрольного косого удара можно записать поле деформации после этих команд. При 180 Гц набор из 91 отсчёта занимает около 46 МиБ.

```bash
"$out/BodyField" --bake "$data/runtime/saray.soft" "$out/hit.bin" 180 91 .22 .58 2.15 0 0 -1 16 .16 -12
```

Проверены также синтаксис сценариев PowerShell, воспроизведение MP4 декодером FFmpeg и 12 сочетаний режима, ракурса и ширины окна в интерактивном сравнении через локальный HTTP. Ниже фактические результаты 14 тестов. У теста упаковки сохранена только сводная строка, чтобы не публиковать локальные пути и имена тестовых EXE.

## BuildWindows

```text
Win64 fixture passed: default, package-only and six failure paths.
```

## ShotReport

```text
ShotReport passed with 12 synthetic views, 1440 samples, percentiles, NA and 9 rejection cases.
```

## TicoTail

```text
Tico SX lens clearance (mm): 5.33884 / 5.33884
```

## Tico

```text
Tico SX 1998, 15 panels, 333010 triangles, arches, glazing, lights and winding OK
```

## TicoNose

```text
Tico SX nose OK: grille, lamp seats, reflectors, indicators, lenses and normals
```

## TicoApron

```text
Tico panel 2, style 1, 37448 triangles, arch min 29.8 cm
Tico panel 2, style 2, 39624 triangles, arch min 29.8 cm
Tico panel 3, style 1, 27232 triangles, arch min 29.5083 cm
Tico panel 3, style 2, 28192 triangles, arch min 29.5083 cm
```

## ShotPlan

```text
Shot plan: 12 views, 1440 measurements, no screenshots during sampling
```

## Weather

```text
Weather OK, 1440 min, 24-144 Hz, five views, seamless midnight and reversals
```

## Style

```text
Garage HUD OK: 24 cars, Q/E, drive, repair, tuning availability
Style OK: 231 options, 251 fit rules
Axles OK: 14592 corner checks
Pins OK: 22 anchors, 11 selectable in overview
Gallery OK: 5 panels, 275 assignments, compare, undo, 20 opacity steps
Garage v4 OK: 300 text layers, 65205 bytes
Garage save OK: 41 keys, 300 layers, 33938 bytes, atomic rejection
```

## Panels

```text
saray 2.08 0.82 0.97 0.796 0.71 0.785449 27 157
klassik 2.0482 0.82033 0.9803 0.784 0.69347 0.787648 26 197
klin 2.044 0.87 0.971 0.778 0.722 1.08692 27 228
torp 2.07 1 0.95 0.676 0.709 1.08367 26 161
partner 2.078 1.0017 0.9694 0.6655 0.727 0.953653 27 214
granit 1.9618 0.994 0.9695 0.6609 0.707 0.945967 26 265
dps 2.16 1 0.98 0.706 0.727 0.94492 26 199
```

## BodyField

```text
Hood arc / span: 0.967488 0.951031 0.979327, second fold 5.63531 cm
Oblique 72 km/h at 180 Hz, sampled peak 57.2186 cm, residual 41.7879 cm, broken 80
Oblique 72 km/h at 120 Hz, sampled peak 57.4963 cm, residual 41.7879 cm, broken 80
Oblique 72 km/h at 60 Hz, sampled peak 55.7668 cm, residual 41.7879 cm, broken 80
Oblique 72 km/h at 30 Hz, sampled peak 55.7668 cm, residual 41.7879 cm, broken 80
Field OK, 4x32x16x16, dent 51.736 cm, far end 0.443081 cm
Столб   •   70 км/ч  36.1782 cm
Боковой удар   •   58 км/ч  21.191 cm
Удар сзади   •   70 км/ч  42.6422 cm
Стена   •   70 км/ч  26.8057 cm
Вдоль ограды   •   54 км/ч  0.888806 cm
```

## Pair

```text
DPS / torp km/h: 99.4015905 + 60, closing 159.401591
dps: beams 72, frontal crush 0.572840125 m
torp: beams 95, frontal crush 0.844501065 m
Pair OK: 7 x 5 models, momentum, energy, Soft points, spin limit, tangential and parking contacts
```

## SoftFleet

```text
Кузов, см  TestDamage  столб  бок  сзади  стена  ограда
sarai  53.4845  36.1782  21.191  42.6422  26.8057  0.888806
klassik  53.5512  35.3044  20.3248  64.1403  27.5607  0.864961
klin  57.796  42.0463  21.584  35.1817  30.3184  0.384966
torp  57.7282  43.8129  20.947  42.8319  30.3497  0.445195
partner  47.3537  31.2121  19.584  53.2017  18.5126  0.636016
granit  71.2812  69.6688  20.5619  40.031  33.3318  0.524169
dps  46.8849  29.9634  18.5152  53.1299  19.6718  0.634713
Oblique and grazing contact OK, 24 models
```

## Coachwork

```text
"torp_0" vertices moved >5mm: 120862
"dps_0" vertices moved >5mm: 143847
"partner_0" vertices moved >5mm: 142782
"granit_0" vertices moved >5mm: 145840
"saray_0" vertices moved >5mm: 86313
"klassik_0" vertices moved >5mm: 85539
"klin_0" vertices moved >5mm: 110413
Coachwork: 105 panels, 12 drive/traffic bodies, 294 workshop meshes
```
