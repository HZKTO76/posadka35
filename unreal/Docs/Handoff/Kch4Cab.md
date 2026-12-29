# Харовск, Пушкина, 9 · кабина Кч4-276

В UE 5.6 PosadkaBake заменяет 22 грани корпуса и плоской крыши. Кабина теперь имеет выгнутую крышу с фальцами, торцевые листы, два боковых проёма со стальным профилем и резиной, круглые смотровые окна, накладки с заклёпками, поручни и отливы. На боковинах тендера добавлены усилители и отбортовки. Остальные секции и точки крепления сохранены.

![Общий вид со стороны сцепки, Blender](Kharovsk/Cab/monument.jpg)
![Окно, Blender](Kharovsk/Cab/window.jpg)

[Сверху](Kharovsk/Cab/roof.jpg) · [Сквер](Kharovsk/Cab/gardens.jpg) · [Камеры и хеши](Kharovsk/Cab/Pairs.json). В обеих колонках реальные P35M из одного положения. Свет и шейдеры воспроизведены приближённо в Blender Cycles 4.3.2.

## Достоверность и стоимость

[Фото и привязка](Kch4Mechanism.md) подтверждают пропорции спереди. Архивная фотография Сергея Болашенко от 03.06.2005 даёт мало сведений о кабине. Размеры проёмов 800 × 700 мм и положение боковых стёкол взяты из игровой модели. Швы, форма арки, поручни, круглые окна и детали тендера реконструированы. Нужны современные фотографии с двух боков и со стороны тендера. Стекло MI84 остаётся непрозрачным с исходной текстурой, интерьер не виден. Покрытие листов и соседние фасады требуют дальнейшей проработки.

* Затронут только MI66 в city_18. Сохранены прежние 16 184 треугольника, добавлены 7 506 вместо 22. Чистое изменение всей плитки составляет +7 484 треугольника, +10 216 вершин и +457 584 байта P35M. Материалов и источников света не добавлялось. Стоимость Nanite и GPU в движке ещё не измерена.
* Совпадение 8 углов стёкол проверяется на уровне float32, с обеих сторон зазор нулевой. [63 луча из камеры до и после](Kharovsk/Cab/Window.csv) попали в MI84. Для MI66/71/68 проверены 40 716 треугольников, 303 516 пар кандидатов. Сквозных пересечений и наложений площадей нет при допуске 0,02 мм. В общей группе по контакту 38 796 треугольников, отдельно четыре звена цепей.
* [Ведущие колёса](Kharovsk/Cab/Contact.csv), [тендер](Kharovsk/Cab/Tender.csv) и [8 пропорций](Kharovsk/Cab/Face.csv) повторно проверены. На 221 плитке прежние 2475 пар CityWalls. Экспорт GCC, Clang 19 и GCC с ASan/UBSan совпал побайтно. В [опыте с округлением P5](Kharovsk/Cab/Precision.csv) нет нулевых или перевёрнутых граней. Это автономная проверка. В Win64 повторить маршрут из Kch4Mechanism, проверить проезд, тени, швы стёкол, блики, Nanite и стоимость кадра на RX 6600.

## Повторение

Из unreal/ после восстановления данных, парных экспортов и [Walk](Walk.md). Для сравнения берём предыдущую версию заголовка из 1bdf509 без переключения рабочей ветки. Нужна фотография из [проверки передней части](Kch4Mechanism.md) только для проверки пропорций.

```sh
set -e
export OPENBLAS_NUM_THREADS=1
b=Saved/TrainCheck/Independent
a=Saved/CabFinal
mkdir -p "$a" "$b"
git show 1bdf509:unreal/Source/PosadkaBake/Private/P35KharovskLocomotive.h > "$b/P35KharovskLocomotive.h"
for r in "$b" "$a"; do
  g++ -std=c++20 -O2 -I"$r" -ISource/PosadkaBake/Private Tests/KharovskLocomotive.cpp -o "$r/check"
  "$r/check" Content/PosadkaData/meshes "$r"
done
python3 -B Tests/Kch4Cab.py "$b/Mechanism" "$a/Mechanism"
python3 -B Tests/LocomotiveAssembly.py "$a"
python3 -B Tests/CityPrecision.py "$a" Saved/DoorKit/Combined "$a/Precision"
python3 -B Tests/Kch4Contact.py "$a/Mechanism" --out "$a/Contact.csv"
python3 -B Tests/TenderContact.py "$a/Mechanism" "$a/Tender.csv"
python3 -B Tests/LocomotiveRoads.py "$a" Saved/DoorKit/Combined/After Saved/Porches/g++-out/After --mechanism
```

### Памятник Кч4-276 на Пушкина, 9

В качестве исходного состояния нужен точный экспорт из предыдущей ревизии `Tests/KharovskLocomotive.cpp` без округления P5, 5 433 336 байт. Подготовить оба P35M каждой пары, включая неизменённый detail_18. В этой среде готовы `Saved/TrainCheck/Independent/Mechanism` и `Saved/CabFinal/Mechanism`.

```sh
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
d=Saved/CabFinalViews
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json 201.60 -573.6 202.27 -576.35 196.1 -587.7 190.5 -594.0 "$d/Flora.json"
for stage in Before After; do
  p=Saved/TrainCheck/Independent/Mechanism
  if test "$stage" = After; then p=Saved/CabFinal/Mechanism; fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "$p" --cab "$d/Flora.json" --sites Saved/Walk/Sites.csv --out "$d" --id "$stage" --instances 93 --width 1056 --samples 40 --clean
done
python3 -B Tests/GrilleBoard.py --root "$d" --mode Cab --cab-delta 7484
python3 -B Tests/Kch4Window.py "$d" Saved/TrainCheck/Independent/Mechanism Saved/CabFinal/Mechanism
```

Сравнения и манифест с SHA-256 изображений попадают в `Saved/CabFinalViews/Cab`. Отдельные кадры без подписей `After/monument.png` и `After/gardens.png` сохраняются из буфера рендера с флагом `--clean`. Одинаковые позиции 1044 растений в пределах 18 м от четырёх камер и деревья в радиусе 93 м вокруг памятника. Зона луга обрезана для скорости, шейдеры приближённые, ветра и TSR нет. Стекло MI84 использует исходные UV, цвет и текстуру материала Surface, roughness 0,07, непрозрачность 1. Фото и основания макета указаны в Docs/Handoff/Kch4Mechanism.md.

Сверены полные P35M `city_18` до и после. SHA-256 исходной модели `b00075cfc0474a496c142838ca60a2d9fd66db21501dfb7943c5f196bda79dff`, итоговой `de67ff8e10afeed8035bf8497b63652f3f9dcc9ade103b69ffd45323de0d1e7c`. Число треугольников выросло с 81 906 до 89 390, изменилась только секция MI66. Все восемь углов MI84 после доработки имеют совпадающую вершину MI66, блок MI84 не менялся. Манифесты проверяются попарно. В тестах контролируются все параметры камеры, источники освещения, семя Cycles, позиции и количество деревьев и луговых растений. Изменения рисунка за пределами памятника возможны из-за теней и непрямого света.
