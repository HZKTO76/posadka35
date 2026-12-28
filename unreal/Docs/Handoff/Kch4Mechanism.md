# Кч4-276 · передняя часть, рама и колёсные пары

Ветка `codex/ue56-kch4-mechanism` от `53778ea`. Харовск, C3, сквер у Пушкина, 9. После [устранения дубликата и переноса памятника](KharovskLocomotive.md) PosadkaBake перестраивает три секции city_18. Исходные P35M сохраняются. Проверка версии обоих файлов одинакова для переноса и для новой геометрии.

![Передняя часть после привязки, до и после детализации](Kharovsk/Kch4/case.jpg)

[Крышка](Kharovsk/Kch4/door.jpg) · [Колёса и тяги](Kharovsk/Kch4/driving.jpg) · [Сбоку](Kharovsk/Kch4/pushkina.jpg) · [Камеры и хеши](Kharovsk/Kch4/Pairs.json). Положение модели одинаковое в обеих половинах.

![Оба этапа по сравнению с исходным сквером](Kharovsk/Kch4/C3/square.jpg)

Оба этапа вместе · [Сверху](Kharovsk/Kch4/C3/overhead.jpg) · [Со стороны сцепки](Kharovsk/Kch4/C3/head_on.jpg) · [Сбоку](Kharovsk/Kch4/C3/pushkina.jpg) · [Камеры и хеши](Kharovsk/Kch4/C3/Pairs.json). Blender 4.3.2 Cycles, геометрия P35M проекта, фиксированные камеры и свет, вне UE. © Участники OpenStreetMap, ODbL 1.0.

## Что подтверждено и что реконструировано

- [Фотография Сергея Болашенко, 03.06.2005](https://commons.wikimedia.org/wiki/File:Locomotive_in_Kharovsk.jpg), [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/). По цветовым границам на 360 лучах и точкам контура звезды проверены пропорции. Радиус коробки принят за 660 мм по исходной модели. Для снимка 600 × 800 без EXIF условный масштаб равен 118,675 пикселя на этот радиус. [До](Kharovsk/Kch4/Before/Face.csv) в допуске 2 из 8 показателей, [после](Kharovsk/Kch4/After/Face.csv) 8 из 8. Это проверка формы при заданном масштабе. Из одного вида нельзя получить точные глубины, размеры или состояние на сегодня. Оригинал фотографии в проект не входит.
- Радиус по хордам 643,44 → 659,50 мм при переходе с 14 на 80 граней. Белая выпуклая крышка радиусом 549,7 мм, уплотнение, красный обод, семь прижимов, петли, рукоять и звезда. Звезда смещена вверх на 95 мм. Разница по вертикали с пропорцией снимка уменьшилась с 17,13 до 0,05 пикселя. По горизонтали осталось 3,93 пикселя. Балка, цепи и буфер ориентированы по фотографии.
- [Источники размеров](Kharovsk/Kch4/WheelSources.csv) · [характеристики серии](https://ru.wikipedia.org/w/index.php?oldid=150612941) · [колея заводской линии по OSM](https://www.openstreetmap.org/way/157912593/history/1). Диаметр ведущих колёс 600 мм. Колея 750 мм принята по линии завода. Нужен замер рельсов самого памятника. Геометрия задней части, расположение трубопроводов, профиль спиц и бандажей, фаза тяг, две оси и диаметр колёс тендера 460 мм реконструированы по свободному месту и размерам исходной модели. Нужны современные фотографии сбоку и сзади с контрольным масштабом.

## Что проверено в экспорте

1. [Изначально](Kharovsk/Locomotive/Rail.csv) восемь колёс проходили примерно на 60 мм в стороне от рельсов, тендер висел без опор. Теперь [восемь ведущих](Kharovsk/Kch4/Contact.csv) и [четыре колеса тендера](Kharovsk/Kch4/Tender.csv) стоят на рельсах без вертикального зазора с допуском 0,02 мм. Колея 750,003 мм, перекрытие бандажа и головки около 70 мм. Зазор гребня ведущих колёс до рамы 20 мм, фаза кривошипов 90° с ошибкой до 0,00046°. Это точность расчёта сетки.
2. В области памятника на MI66, MI71 и MI68 проверены 33 232 треугольника. SAT с порогом 0,02 мм, 248 724 пары кандидатов, ноль сквозных пересечений и наложений площадей. В общей группе по контакту 31 312 граней, отдельно проходят четыре подвижных по конструкции звена цепей по 480 граней каждое. Проверены нормали, UV, индексы, сохранность остальных граней и секций. Вне этого объёма, включая стекло будки и верх тендера, проверялась неизменность данных. В игре это статичный объект.
3. GCC и Clang 19 дали одинаковые файлы. На 221 участке при актуальных крыльцах и вокзале сохранились 2475 пар контактов CityWalls и 299 дорог. Проверка обхода на автомобиле и коллизий после cook остаётся открытой.

| Показатель city_18 | После переноса | После детализации | Разница |
|---|---:|---:|---:|
| Вершины | 91 071 | 123 617 | +32 546 |
| Треугольники | 50 240 | 81 906 | +31 666 |
| Размер P35M, байт | 3 881 688 | 5 433 336 | +1 551 648 |
| Секции | 20 | 20 | 0 |

Материалы и освещение не менялись. Для city_18 применяется CTF_UseComplexAsSimple. Проверить стоимость cook, размер коллизии, стриминг, тени, LOD и время кадра. Сохраняются грубые формы кабины, корпуса тендера и части двора, нет подтверждения окраски и износа на сегодня. Геодезическая точность 1:1 и фотореализм пока не подтверждены.

## Повторение

Из unreal после RestoreData с C++20, NumPy, SciPy, Pillow, DejaVu Sans и Blender 4.3.2. Для проверки цвета положить исходный JPEG с Wikimedia в Saved/Kch4. Без --photo тест использует зафиксированные замеры. Для дорожной проверки подготовить два каталога из [проверки лестницы](StationSteps.md).

```sh
export OPENBLAS_NUM_THREADS=1
d=Saved/Kch4
mkdir -p "$d"
g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -ISource/PosadkaBake/Private Tests/KharovskLocomotive.cpp -o "$d/check"
"$d/check" Content/PosadkaData/meshes "$d"
python3 -B Tests/LocomotiveAssembly.py "$d"
python3 -B Tests/Kch4Contact.py "$d/Mechanism" --out "$d/Contact.csv"
python3 -B Tests/TenderContact.py "$d/Mechanism" "$d/Tender.csv"
python3 -B Tests/LocomotiveFace.py --meshes "$d/After" --photo "$d/Locomotive_in_Kharovsk.jpg" --out "$d/Original"
python3 -B Tests/LocomotiveFace.py --meshes "$d/Mechanism" --photo "$d/Locomotive_in_Kharovsk.jpg" --out "$d/Front" --fixed
python3 -B Tests/LocomotiveRoads.py "$d" Saved/Entry/HEAD/After Saved/Porches/After --mechanism
for rev in After Mechanism
do
  close=kch-before
  wide=train-before
  origin=Before
  if test "$rev" = Mechanism
  then
    close=kch-finish
    wide=train-complete
    origin=Mechanism
  fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --square --patch "$d/$rev" --id "$close" --width 1096 --samples 32 --views door driving case pushkina
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --square --patch "$d/$origin" --id "$wide" --width 1080 --samples 24 --views square overhead pushkina head_on
done
python3 -B Tests/GrilleBoard.py --mode Kch4
python3 -B Tests/GrilleBoard.py --mode C3
```

На Windows с UE 5.6 из корня репозитория выполнить сборку и заезд с улицы Пушкина к X 20630, Y −57760 см.

```powershell
$engine = $env:UE_ROOT
.\unreal\Prepare.ps1 -Engine $engine -Smoke -Play -Car vaz2114
.\unreal\Prepare.ps1 -Engine $engine -Dusk -Play -Car vaz2114
```

Зафиксировать камеры, объехать постамент и старую точку X 21400, Y −58900 см. Проверить тени и зазоры при движении, коллизию, исчезновение деталей на дистанции и повторную загрузку. Снять stat Unit, stat GPU и stat RHI на RX 6600 в 1440p TSR для обеих версий.
