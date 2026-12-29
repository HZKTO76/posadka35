# Харовская · козырёк и опоры

![Крыльцо от площади, все четыре этапа](Kharovsk/Awning/All/cityentry.jpg)

[Вид от остановки](Kharovsk/Awning/All/stop.jpg) · [С Архангельской](Kharovsk/Awning/All/lane39.jpg) · [Ближе к входу](Kharovsk/Awning/All/awning39.jpg) · [Снизу](Kharovsk/Awning/All/under39.jpg) · [У основания](Kharovsk/Awning/All/post39.jpg) · [Шесть общих камер](Kharovsk/Awning/All/Pairs.json)

Blender 4.3.2 Cycles по фактическим сеткам P35M для запекания UE. Слева состояние перед [доработкой лестницы](Forecourt.md), справа учтены также [покрытие](ForecourtWest.md), [вход](TownDoor.md) и навес. Для обеих сторон использованы одинаковые исходные карты, освещение и камеры. Положение, ширина 4,4 м, вынос около 2 м и оси стоек взяты из проекта. Уклон, фальцы и способ крепления выбраны для игры. Подтверждения этих деталей по независимому снимку со стороны города нет. [Что показывает карта](ForecourtMap.md). © Участники OpenStreetMap, ODbL 1.0.

## Отдельное сравнение навеса

![Снизу](Kharovsk/Awning/under39.jpg)

[Основание](Kharovsk/Awning/post39.jpg) · [Складки листа](Kharovsk/Awning/awning39.jpg) · [Вход](Kharovsk/Awning/cityentry.jpg) · [Остановка](Kharovsk/Awning/stop.jpg) · [Подъезд](Kharovsk/Awning/lane39.jpg) · [Параметры](Kharovsk/Awning/Pairs.json)

Сток от фасада обеспечен перепадом 64 мм по проектной поверхности. Одиннадцать полос соединены десятью фальцами высотой 23 мм. По краю отогнут капельник. Снизу сохранён профиль листа, на торцах и сгибах используется ровный участок исходного материала. Под настилом проходит поперечная балка. Каждая стойка получила скруглённые углы, подкос, верхнюю пластину и опорную пяту 170 × 170 мм с четырьмя анкерными головками и шайбами. Центры стоек на расстоянии 4 м друг от друга. Перед выносом в соседнюю версию сверяются все 72 исходные вершины навеса и стоек, допуск 0,1 мм.

[30 замеров](Kharovsk/Awning/Folds.csv) проверяют высоту фальцев и уклон. [192 точки](Kharovsk/Awning/Seats.csv) проверяют контакт опор с плитой, шайб с пластинами и оголовков с балкой. Отклонение меньше 0,02 мм на исходных треугольниках. Проверены касания между 11 391 парой внутри конструкции и 96 парами у площадки. Сквозных пересечений и совпадений площадей тест SAT не выявил. У стены заложен отступ 0,25 мм, в пределах шага квантования. После обработки UE проверить просветы и тени на стыке. [Шаг 0,3125 мм](Kharovsk/Awning/StationPrecision.csv) сохраняет ненулевую площадь и ориентацию граней. [257 пар на границах](Kharovsk/Awning/StationBorders.csv) с восемью соседними плитками проверены по исходным P35M, максимум 0,242 мм.

## Стоимость до обработки движком

| Участок | Вершины | Треугольники | Байт P35M |
|---|---:|---:|---:|
| Только навес, прирост city_39 | +3952 | +1976 | +165 984 |
| Все четыре этапа, city_39 | 98 025 → 104 929 | 53 061 → 58 269 | 4 165 872 → 4 476 912 |
| Все четыре этапа, detail_39 | 267 111 → 269 979 | 152 396 → 155 156 | 11 445 072 → 11 581 440 |

Сохранены 19 и 26 секций. Новых материалов и источников света нет. Для обоих файлов порядок операций до AddSection воспроизведён из сырых данных. Секции совпали побайтно с экспортом для кадров. Проверка сборками GCC, Clang 19 и GCC с ASan и UBSan прошла. Следующий этап — [проверка в Windows](StationTruss.md#проверка-в-windows). Проверить сглаживание и упрощение, дальний вид вывески, дождь, тени и коллизии. Фактическая стоимость на RX 6600 и визуальный результат в UE пока неизвестны.

## Повторение

Из unreal после TownDoor с тем же каталогом BankVerify и базой StationTruss.

```sh
d=Saved/Forecourt
flags="-std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -ISource/PosadkaBake/Private -ISource/Posadka35"
g++ $flags Tests/Awning.cpp -o "$d/awning"
"$d/awning" "$d/Door" "$d/Awning"
g++ $flags Tests/TownBake.cpp -o "$d/bake"
"$d/bake" Content/PosadkaData/meshes "$d/Awning" awning
python3 -B Tests/Awning.py "$d/Door" "$d/Awning" "$d/AwningQA"
python3 -B Tests/StationPrecision.py --joint "$d/Awning" --awning --out "$d/AwningQA"
for id in TownBase AwningBefore AwningAfter; do
    p=Saved/Platform/Truss/After
    if [ "$id" = AwningBefore ]; then p="$d/Door"; fi
    if [ "$id" = AwningAfter ]; then p="$d/Awning"; fi
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/StationPreview.py -- --forecourt --patch "$p" --sites Saved/BankVerify/Sites.csv --out "$d/Views" --id "$id" --width 900 --samples 52 --instances 75 --ev -.26 --views under39 post39 awning39 cityentry stop lane39
done
for mode in Awning TownFront; do python3 -B Tests/GrilleBoard.py --mode "$mode" --root "$d/Views"; done
```
