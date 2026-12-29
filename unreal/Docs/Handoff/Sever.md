# «Север» · крепление вывески спорткомплекса

Точка 25 из [реестра](KharovskPlaces.md). При подготовке detail_14 в PosadkaBake после футбольных ворот исправлены высота крепления и опоры. Сохранены 13 фонарей, сетка ворот и все посторонние секции. Настоящее положение вывески и оформление фасада требуют фото с улицы.

![Вид из двора, Blender](Kharovsk/Sever/sever.jpg)
![Улица Свободы, Blender](Kharovsk/Sever/svobody.jpg)

[Камеры и хеши](Kharovsk/Sever/Pairs.json) · [Уличные точки после](Kharovsk/Sever/Approaches.csv) · [Лучи видимости](Kharovsk/Sever/Sight.csv) · [Опоры](Kharovsk/Sever/Pads.csv). Из 22 направлений к 11 табличкам в городских секциях открыты 20. Две остальные направлены на вокзал с тыльной стороны. [Высоты до](Kharovsk/Sever/Before/Signs.csv) и [после](Kharovsk/Sever/After/Signs.csv). [Пересечения до](Kharovsk/Sever/Before/Crossings.csv) и [после](Kharovsk/Sever/After/Crossings.csv). В этой ревизии остаётся отдельное пересечение верхней кромки MI144 с навесом у «Мира».

Аудит грунта проходит по 401 точке нижней кромки каждой из 11 табличек. Сечение конечной плоскости проверяется с допуском 0,1 мм. Отклонение по нормали измеряется 27 лучами длиной 3 м. Метрика возвращает первое пересечение с плотной геометрией, включая заднюю стенку корпуса. У MI122 в detail_14 до исправления MI78 из city_49 перекрывал 56,164% площади, центр был на 49,16 мм ниже грунта. Соседний цоколь MI70 уходит в землю, видимая стена MI93 выше грунта. Две ступени MI70 возле двери по соседству заглублены независимо от этой таблички, обследование крыльца требуется отдельно.

Крепление реконструировано в свободной полосе оригинального атласа MI93, строки 220–304. После подъёма на 3,63203125 м корпус занимает строки 224,703–299,297. 24 торцевые вершины шести скоб прилегают к фасаду с погрешностью до 0,0032 мм. Горизонтальная привязка, размеры, надпись и UV исходной вывески сохранены. Название и вход не подтверждены фотосъёмкой. Дополнительно 1524 вершины и 666 треугольников MI71, 62 856 байт до cook, число секций и коллизии не изменены. GCC и Clang 19 дали одинаковые P35M.

Исходные камеры A и B смотрят на геометрический центр. В сетке 21×11 перекрыто 131 и 126 лучей соответственно. После исправления оба набора свободны для city и detail. В эту проверку не входят инстансы деревьев, трава и трафик. На рендере с точки B листва частично скрывает вывеску. Кадры Blender Cycles по P35M, освещение и материалы приближённые. В UE проверить стриминг, тени, свечение, коллизию и стоимость. География © участники OpenStreetMap, ODbL 1.0, узел 6542088530 от 24.10.2023, контур 261827892 от 12.06.2019. Привязка фасада к реальному контуру требует отдельной проверки.

## Воспроизведение

Из unreal подготовить по предыдущим проверкам Saved/PitchFinal/After, Saved/CabFinal/Mechanism, Saved/DoorKit/Combined/After, Saved/Walk и Saved/SpruceCollar/Final/Near. Для контроля фиксированных исходных точек использовать CSV подходов до перемещения MI122. При необходимости заменить путь `--approaches` на сохранённый Approaches.csv из аудита мест.

```sh
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/Sever
mkdir -p "$d"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -ISource/Posadka35 -ISource/PosadkaBake/Private Tests/Sever.cpp -o "$d/check"
"$d/check" Content/PosadkaData/meshes "$d/After"
clang++-19 -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -ISource/Posadka35 -ISource/PosadkaBake/Private Tests/Sever.cpp -o "$d/clang"
"$d/clang" Content/PosadkaData/meshes "$d/After" compare
python3 -B Tests/SeverSight.py --approaches Docs/Handoff/Kharovsk/Places/Approaches.csv
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -474.18938 -87.87797 -437.525 -39.725 "$d/Flora.json"
for stage in Before After; do
  p=Saved/PitchFinal/After
  if test "$stage" = After; then p="$d/After"; fi
  python3 -B Tests/PlaceMounts.py --out "$d/$stage" --sever "$p"
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --sever "$d/Flora.json" --patch "$p" --sites Saved/Walk/Sites.csv --out "$d/Views" --id "$stage" --width 784 --samples 26 --instances 85 --views sever svobody
done
python3 -B Tests/GrilleBoard.py --mode Sever --root "$d/Views"
```
