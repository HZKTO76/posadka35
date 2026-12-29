# Харовская · городской вход

![Створки](Kharovsk/TownDoor/citydoor.jpg)

[Скобы](Kharovsk/TownDoor/pull39.jpg) · [Петля](Kharovsk/TownDoor/jamb39.jpg) · [Фрамуга](Kharovsk/TownDoor/lintel39.jpg) · [С площади](Kharovsk/TownDoor/cityentry.jpg) · [От остановки](Kharovsk/TownDoor/stop.jpg) · [Камеры и SHA-256](Kharovsk/TownDoor/Pairs.json)

Blender 4.3.2 Cycles, P35M после [исправления площадки](ForecourtWest.md). Свет и материалы приближены. Игровой проём 2 × 2,6 м сохраняет положение и размеры. [Картографическая привязка и пробелы](ForecourtMap.md). В реестре есть снимки со стороны путей. Для стороны города требуется современный снимок с сопоставимой точки. Конструкция двери и фурнитура — художественная реконструкция по габаритам проекта. © Участники OpenStreetMap, ODbL 1.0.

Две створки по 935 × 2088 мм, шесть петель, нижние филёнки, замочная накладка, штапики, уплотнения и фрамуга. На каждой створке стекло 735 × 1130 мм, над ними 1800 × 320 мм. Ширина среднего зазора 6 мм. MI84 оставлен отражающим непрозрачным материалом с исходной подложкой. Интерьера и анимации открывания здесь нет.

[Зазор](Kharovsk/TownDoor/Pulls.csv) между каждой старой ручкой и ближайшей кромкой рамы составлял 71,06 мм по двум координатам. Четыре новых основания проверены по 16 точкам каждое, отклонение от плоскости створки до 0,00068 мм до квантования. У скоб и петель UV вдоль металла, поперёк взята плоская часть MI68 между рёбрами профилированного листа. [Остекление](Kharovsk/TownDoor/Panes.csv) проверено по исходному атласу в прямоугольниках охвата билинейной фильтрации и уменьшения усреднением на уровнях 0–4. Разброс цвета по горизонтали до 1/255, соседние строки отличаются до 2/255. Реальные сжатие и фильтрацию UE проверить отдельно.

## Запекание и контроль

В PosadkaBake замена выполняется после StreetLayout, который разделяет 54 ребра в MI66. Первый вариант до этого шага попадал в другую группу граней. TownBake воспроизводит порядок преобразований от двух исходных P35M до передачи в AddSection. Все 19 секций city_39 и 26 секций detail_39 совпали побайтно с экспортом для кадров. На city_39 прибавились 2448 вершин и 2896 треугольников, 122 880 байт в P35M. Итог 56 293 и 155 156 треугольников соответственно. Число секций и источников света сохранилось. Сборки C++20 GCC, Clang 19 и GCC с ASan и UBSan дали одинаковые данные.

Проверка по разделяющим осям находит 17 778 пар, касающихся внутри узла, и 34 у откосов. Сквозных пересечений и совпадений по площади у новых частей нет. На [сетке 0,3125 мм](Kharovsk/TownDoor/StationPrecision.csv) исчезнувших и перевёрнутых граней нет. Максимум на [257 парах у соседних плиток](Kharovsk/TownDoor/StationBorders.csv) 0,242 мм. Это измерение входной геометрии. В [Windows](StationTruss.md#проверка-в-windows) проверить тонкие зазоры, стекло и крепёж в движении при разной погоде, коллизию и профиль RX 6600.

Из unreal после ForecourtWest с копией detail_39 в West и тем же BankVerify

```sh
d=Saved/Forecourt
flags="-std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -ISource/PosadkaBake/Private -ISource/Posadka35"
g++ $flags Tests/TownDoor.cpp -o "$d/door"
"$d/door" "$d/West" "$d/Door"
g++ $flags Tests/TownBake.cpp -o "$d/bake"
"$d/bake" Content/PosadkaData/meshes "$d/Door"
python3 -B Tests/TownDoor.py "$d/West" "$d/Door" "$d/DoorQA"
python3 -B Tests/StationPrecision.py --joint "$d/Door" --door --out "$d/DoorQA"
for id in DoorBefore DoorAfter; do
    p="$d/West"
    if [ "$id" = DoorAfter ]; then p="$d/Door"; fi
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/StationPreview.py -- --forecourt --patch "$p" --sites Saved/BankVerify/Sites.csv --out "$d/Views" --id "$id" --width 900 --samples 52 --instances 75 --ev -.26 --views citydoor pull39 jamb39 lintel39 cityentry stop
done
python3 -B Tests/GrilleBoard.py --mode TownDoor --root "$d/Views"
```
