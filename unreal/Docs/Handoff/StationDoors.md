# Харовская · два входа со стороны путей

Ветка `codex/ue56-station-doors` от `0b1b9cc`. В B3 оба входа получили по две створки. У каждого полотна два наружных стекла, заглублённая нижняя филёнка, штапики, уплотнение, три петли и дуговая скоба Ø26 мм на двух опорах. Стекло расположено на 15 мм за краем штапика. Крепления скоб начинаются на поверхности створки. У старой одиночной ручки до неё оставалось 55 мм. Изменения применяются в PosadkaBake к проверенной паре плиток. Габариты исходных проёмов, откосы и привязка здания сохранены.

![Левый вход до и после](Kharovsk/Doors/left_door.jpg)

[Скобы](Kharovsk/Doors/pull.jpg) · [Правый вход](Kharovsk/Doors/right_door.jpg) · [Крыльцо](Kharovsk/Doors/entry.jpg) · [Общий вид](Kharovsk/Doors/facade.jpg) · [Камеры, свет и контрольные суммы](Kharovsk/Doors/Pairs.json). Blender 4.3.2 Cycles, диагностический дневной свет, реальные P35M проекта, вне UE. © Участники OpenStreetMap, ODbL 1.0.

## Что подтверждает фотография

[Снимок Macs24 от 15 августа 2013 года](https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg) · [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/). По яркости проверены восемь областей остекления. Главная камера та же, что в [исследовании фасада](StationGrilles.md). Для локального сравнения приведены границы наружного проёма к соответствующим четырём точкам на снимке. Площадь совпадения — пересечение масок стекла, делённое на их объединение. Заслонение скобами и перилами в расчёт не входит.

| [Остекление](Kharovsk/Doors/DoorOverlap.csv) | По проёму до → после | В общем кадре до → после |
|---|---:|---:|
| D1 слева | 45,30 → 86,56% | 7,99 → 6,69% |
| D2 справа | 45,41 → 87,78% | 4,37 → 5,13% |

В общей проекции совпадение левой двери ухудшилось. Среднеквадратическая ошибка [восьми центров](Kharovsk/Doors/DoorCenters.csv) после правки 62,88 px в полном кадре и 1,63 px после приведения к проёму. У [32 углов](Kharovsk/Doors/DoorCorners.csv) соответственно 63,11 и 1,89 px при разрешении 3792 × 2007. Исходное общее поле за дверью не даёт четырёх независимых центров. Калибровка и размер здания требуют дополнительных наблюдений. Сдвигать фасад по одному виду было бы преждевременно.

[Стёкла 350 × 550 мм](Kharovsk/Doors/DoorGlass.csv), [скобы](Kharovsk/Doors/DoorHandles.csv), фурнитура и глубина посадки оценены относительно проектного проёма 1350 × 2950 мм. Это реконструкция, прямых обмеров нет. У MI84 сохранено непрозрачное наружное остекление с имитацией отражения. На сцене ещё нет читаемой таблички и двух светильников над входами. Актуальный вид после 2013 года и точность 1:1 не установлены.

## Проверки

- GCC и Clang 19 дали побайтно одинаковые P35M. У city_39 добавились 4904 вершины и 5796 треугольников, 48 треугольников заменены. Всего 31 277 вершин и 22 305 треугольников. Размер 1 147 764 → 1 393 860 байт. Использованы прежние MI66, MI68 и MI84. Плитка detail_39 идентична предыдущей.
- Проверены обход, нормали, ссылки и все 5844 треугольника двух входов. Сквозных пересечений, наложений площадей и касаний за пределами откосов не выявлено. Список из 2468 контактов CityWalls совпал. Повторены проверки 616 креплений, 765 сечений колеи, профиля платформы и фонарей.
- Цена на GPU и в памяти после cook неизвестна. Стальные ручки входят в основной слой city. При проверке в UE нужны профили коллизий, касаний при проезде, LOD, бликов на скобах, полос соседних ячеек атласа на дальних mip и теней днём и в сумерках.

## Как повторить

В каталоге unreal после RestoreData. Для контактов подготовить Saved/Porches/After по инструкции [проверки перрона](KharovskStation.md). Для проверки источника добавить к StationDoorPhoto.py параметр `--photo Kharovskaya_railway_station_2013.jpg` с оригиналом по ссылке.

```sh
for rev in 0b1b9cc HEAD
do
  d="Saved/DoorCheck/$rev"
  mkdir -p "$d"
  git show "$rev:unreal/Tests/KharovskStation.cpp" > "$d/Station.cpp"
  git show "$rev:unreal/Source/PosadkaBake/Private/P35KharovskStation.h" > "$d/P35KharovskStation.h"
  g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private "$d/Station.cpp" -o "$d/check"
  "$d/check" Content/PosadkaData/meshes "$d"
  id=door-before
  if test "$rev" = HEAD; then id=door-final; fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "$d/After" --id "$id" --width 1152 --samples 48 --facade Docs/Handoff/Kharovsk/Grilles/Camera.json --views left_door right_door pull entry facade
done
a=Saved/DoorCheck/0b1b9cc/After
b=Saved/DoorCheck/HEAD/After
python3 -B Tests/StationDoors.py "$a" "$b" --porches Saved/Porches/After
python3 -B Tests/StationDoorPhoto.py --before "$a" --after "$b"
python3 -B Tests/GrilleBoard.py --mode Doors
```

На Windows из корня выполнить `.\unreal\Prepare.ps1 -Engine $engine -Smoke -Play -Car vaz2114` с путём UE 5.6 в переменной engine. Повторить с `-Dusk`. Маршрут к станции и контрольные координаты в [журнале B3](KharovskStation.md). Дальше проверить лестницу и стыки ограждений.
