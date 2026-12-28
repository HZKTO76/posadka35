# Харовская · вход с перрона

Ветка `codex/ue56-station-steps` от `3cdeb0b`. Ячейка B3. Сохранены площадка, ширина марша 6,6 м, семь отметок ступеней и привязка к зданию. В PosadkaBake замкнуты стыки проступей с подступёнками. На передних кромках добавлено скругление радиусом 9 мм. Убраны скрытые боковины внутри крыльев. У нижних трёх ступеней закрыты видимые торцы до основания. Наклонный поручень теперь идёт вдоль марша. Трубы сходятся по общему профилю, опоры стоят на фланцах.

![Вход с перрона в Blender](Kharovsk/Steps/stairs.jpg)

[Нижние ступени](Kharovsk/Steps/tread.jpg) · [Поручень](Kharovsk/Steps/rail.jpg) · [Общий вид](Kharovsk/Steps/entry.jpg) · [Параметры камер](Kharovsk/Steps/Pairs.json). Blender 4.3.2 Cycles с реальными P35M проекта, одинаковые свет и камеры. Вне UE. © Участники OpenStreetMap, ODbL 1.0.

## Измерения на экспортах

| Контроль | До | После |
|---|---:|---:|
| [Щель между ступенями](Kharovsk/Steps/After/Steps.csv), максимум | 1,011 мм | нет открытого стыка, расхождение до 0,004 мм |
| Просвет снизу под [подступёнком](Kharovsk/Steps/After/Bottom.csv) и [боковинами](Kharovsk/Steps/After/Sides.csv) | до 11,531 мм | основание заглублено на 3,469–22,351 мм |
| Проникающие пары треугольников ограждений и окружения | 20 с бетоном и 8 с покрытием | 0 |
| Угол поручня в продольном разрезе | 51,216° | 27,224° |
| Максимальное отклонение [опор](Kharovsk/Steps/After/Supports.csv) от основания | 9,049 мм | менее 0,001 мм по 144 точкам |

[До правки](Kharovsk/Steps/Before/Steps.csv) и [опоры](Kharovsk/Steps/Before/Supports.csv). [Высота](Kharovsk/Steps/After/Height.csv) от кромки до верха трубы около 924 мм по 14 замерам. Допуск на стыки 0,05 мм. Поверхность между отсчётами основания требует проверки в движке. Для перил проверены также самопересечения и допустимые контакты со всеми секциями обоих файлов. Нет наложений площадей.

[Снимок Macs24, 15.08.2013](https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg) · [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/). Видны две горизонтальные трубы на верхнем участке и одиночный поручень на спуске. Угол взят из подъёма 160 мм и шага 311 мм исходной модели. Габариты крыльев и марша пока расходятся с фотографией. Снимка с одной стороны недостаточно для достоверного изменения ширины. Диаметры труб и скругление кромки проектные. Точность реконструкции 1:1 не подтверждена.

## Стоимость и проезды

- GCC и Clang 19 дали побайтно одинаковые экспорты. У city_39 добавлены 104 вершины и 64 треугольника, 4512 байт. У detail_39 добавлены 2614 вершин и 2520 треугольников, 124 344 байта. Материалы и число секций сохранены.
- [Изменения CityWalls](Kharovsk/Steps/After/Clearance.csv) ограничены основанием лестницы и покрытием под ним, MI70 и MI63. Убрано 4 пары и добавлено 11, всего 2475 вместо 2468. До ближайшей оси дороги 46 минимум 44,954 м. Эти контакты описывают пересечение геометрии с грунтом. Дорожная сеть сохранена. Проверены 221 плитка, 299 дорог, 616 креплений, 765 сечений колеи, платформа, фонари и обе двери. 11 тестов погонь и шипов прошли, пять CSV совпали с эталонами.

## Повторение

В каталоге unreal после RestoreData подготовить Saved/Porches/After согласно [проверке перрона](KharovskStation.md).

```sh
for rev in 3cdeb0b HEAD
do
  d="Saved/Entry/$rev"
  mkdir -p "$d"
  git show "$rev:unreal/Tests/KharovskStation.cpp" > "$d/Station.cpp"
  git show "$rev:unreal/Source/PosadkaBake/Private/P35KharovskStation.h" > "$d/P35KharovskStation.h"
  g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private "$d/Station.cpp" -o "$d/check"
  "$d/check" Content/PosadkaData/meshes "$d"
  id=steps-before
  if test "$rev" = HEAD; then id=steps-finish; fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "$d/After" --id "$id" --width 1152 --samples 36 --facade Docs/Handoff/Kharovsk/Grilles/Camera.json --views stairs rail tread entry
done
a=Saved/Entry/3cdeb0b/After
b=Saved/Entry/HEAD
python3 -B Tests/StationEntry.py --meshes "$a" --out Saved/Entry/Before
python3 -B Tests/StationEntry.py --before "$a" --meshes "$b/After" --fixed --steps --out Saved/Entry/After
python3 -B Tests/StationClearance.py "$b" Saved/Porches/After --doors "$a"
python3 -B Tests/GrilleBoard.py --mode Steps
python3 -B Tests/check_pursuit.py
```

На Windows с UE 5.6 выполнить [заезд к вокзалу](KharovskStation.md), осмотреть низ и торцы с обеих сторон при движении, проверить тени и переходы LOD. Проверить фактический профиль коллизий ступеней и видимость слоя detail. Измерить стриминг и стоимость на RX 6600. Далее требуется проверка привязки памятника в соседнем секторе C3.
