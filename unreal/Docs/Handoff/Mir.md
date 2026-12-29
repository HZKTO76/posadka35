# «Мир» на Энергетиков, 11 · положение игровой вывески

![Вывеска у козырька в Blender](Kharovsk/Mir/lip.jpg)
![Общий вид в Blender](Kharovsk/Mir/mir.jpg)

[Зазоры](Kharovsk/Mir/Clearances.csv) · [Опоры](Kharovsk/Mir/Mounts.csv) · [Проверка с улицы](Kharovsk/Mir/Views.csv) · [Камеры](Kharovsk/Mir/Pairs.json)

Главный вход смоделирован в двух плитках. Вывеска MI144 в detail_18 находится на 80 мм перед фасадом MI86 в city_4. В исходном положении её верхние 50 мм попадали внутрь козырька MI68. Из P35M измерены высота над тремя проёмами 880 мм и высота вывески 860 мм. Перенос четырёх вершин по Z на −60 мм оставляет по 10 мм у обоих краёв. Сдвиг на −100 или −150 мм перекрыл бы высоту дверей на 30 или 80 мм. Уровень нижней кромки над грунтом MI78 изменился с 2,59 до 2,53 м. Рисунок вывески и UV сохранены. В полученных 8 см между щитом и стеной теперь размещены металлический корпус, завальцовка, шесть головок и пять опор. С учётом рамки по вертикали остаётся по 6 мм, без неё по 10 мм. Проверка 20 углов пяти опор дала максимальную ошибку до 0,007 мм относительно MI86. Геометрия креплений реконструирована по месту в игровой модели. Корпус добавил 836 вершин и 370 треугольников в существующую MI71. Для обоих объектов используется P35SignCase.h, при этом экспорт «Севера» после извлечения общего кода остался побайтово прежним.

Проверка обработки из командлета в C++20 сравнивает все 20 секций city_18 и 37 секций detail_18 с парой, уже прошедшей сборку паровоза и фонарей. Проверены повторный вызов, независимый повтор сборки и отказы при изменении входа. Реализация Mir::Prepare вызывается для detail_18 после KharovskLocomotive::Prepare. Время жизни Mir::Storage охватывает SaveMesh. Секция MI144 с заголовком P35M занимает 192 байта, SHA-256 `558f465e8fd8c68ba8c9aa182caead2ce20fe0c20f96bbbab9e851708158cb52`. Дополнительный диапазон MI71 сохраняется в MirMetal.p35. Экспорт совпал у GCC и Clang 19. Базовая пара без поправки на вывеску имеет следующие SHA-256.

- city_18.p35 — `de67ff8e10afeed8035bf8497b63652f3f9dcc9ade103b69ffd45323de0d1e7c`
- detail_18.p35 — `72f0222f18104e17cc4c5211cb966cc9ff61571b4a92b943705215971fac5617`

## Повтор из unreal

Подготовить по предыдущим проверкам паровоза и кабины Saved/Cab/Mechanism, таблицу Docs/Handoff/Kharovsk/Places/Approaches.csv, исправление «Севера» в Saved/Sever/After и станцию Saved/DoorKit/Combined/After. Для Blender также нужны Saved/Walk/Sites.csv и меши елей Saved/SpruceCollar/Final/Near. Таблицу подходов можно заменить исходной из замеров мест. MirSight использует координаты глаз, без заимствования исходного направления взгляда.

```sh
set -eu
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/Mir
mkdir -p "$d"
flags="-std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic -ISource/Posadka35 -ISource/PosadkaBake/Private"
g++ $flags Tests/Mir.cpp -o "$d/check"
"$d/check" Content/PosadkaData/meshes Saved/Cab/Mechanism "$d/After"
clang++-19 $flags Tests/Mir.cpp -o "$d/clang"
"$d/clang" Content/PosadkaData/meshes Saved/Cab/Mechanism "$d/After" verify
python3 -B Tests/MirSight.py --approaches Docs/Handoff/Kharovsk/Places/Approaches.csv
for stage in Before After; do
  set --
  if test "$stage" = After; then set -- --mir "$d/After/MI144.p35"; fi
  python3 -B Tests/PlaceMounts.py --out "$d/Report/$stage" --train Saved/Cab/Mechanism --sever Saved/Sever/After "$@"
  set --
  if test "$stage" = After; then set -- --mir-sign "$d/After/MI144.p35"; fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --mir --patch Saved/Cab/Mechanism --sites Saved/Walk/Sites.csv --out "$d/Views" --id "$stage" --width 800 --samples 32 --instances 50 "$@" --views mir lip
done
python3 -B Tests/GrilleBoard.py --mode Mir --root "$d/Views"
```

## Результаты и ограничения

Раньше в MI86 упирались 18 из 27 лучей по нормали и два из четырёх угловых. Верхний ряд из девяти лучей проходил над перемычкой до MI83 в 2,28 м. После переноса 27 из 27 и четыре угловых упираются в MI86 в 80 мм. Из двух дорожных точек у Энергетиков контрольная сетка 21×11 включает обе кромки. В каждой точке верхний ряд из 21 луча пересекал MI68, теперь перекрыто 0 из 231. Луч к центру свободен в обеих версиях. Проверяются непрозрачные грани city и detail, без деревьев, транспорта и стриминга. В общем аудите 11 вывесок число пересечений с плотными поверхностями сократилось с одного до нуля. Для остальных десяти таблица совпадает. Итоги хранятся в Report, камеры и контрольные суммы в Views/Mir/Pairs.json. Тест кромки козырька и аудит стен используют линии до плоскости щита без корпуса. Отдельно проверены два набора по 231 лучу к надписи с отступом 5 мм внутрь от шва. Рамка их не перекрывает.

Пары mir и lip получены в Blender 4.3.2 Cycles по P35M с одинаковым светом и камерами при 800×450 и 32 отсчётах. В сцене 375 883 → 376 253 треугольника, из них у detail_18 соответственно 149 671 → 150 041. Скрипт заменяет секцию MI144 в памяти, добавляет новый диапазон MI71 и записывает обе контрольные суммы. Материалы и свет приблизительны. В UE 5.6 Win64 нужно проверить запекание, совместную видимость city_4 и detail_18 на переходах стриминга, тени у кромок, вид из машины и LOD.

География © участники OpenStreetMap, ODbL 1.0, [контур 195423535, версия 3 от 08.05.2026](https://www.openstreetmap.org/way/195423535/history/3). В OSM объект обозначен как кинотеатр. Надпись «Культурно-досуговый центр» унаследована из проекта. Назначение, фактический фасад и высота вывески требуют отдельной проверки по натурным данным.
