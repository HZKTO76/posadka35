# Харовская · пять решёток со стороны путей

Ветка `codex/ue56-station-grilles` от `118df9b`. В ячейке B3 добавлены пять стальных решёток в ближней секции detail_39. На каждом окне четыре вытянутые петли со стыками под 45°, короткие стойки, пять поперечин и шесть креплений к откосам. Детали сделаны в PosadkaBake по углам исходных стёкол. Кромки с фасками. Светлая окраска с лёгким загрязнением у подоконника. Участок проездов и сцена за пределами проёмов сохранены.

![Среднее окно левой группы](Kharovsk/Grilles/grille.jpg)

[Правое крыло](Kharovsk/Grilles/wing.jpg) · [Общий вид до и после](Kharovsk/Grilles/facade.jpg) · [Камеры и хеши](Kharovsk/Grilles/Pairs.json) · [Измерения прутков](Kharovsk/Grilles/BarProfile.csv)

На каждой паре реальная геометрия P35M, Blender 4.3.2 Cycles, 24 отсчёта, одинаковые камеры и диагностический дневной свет. Кадры вне UE. В виде по фотографии особенно заметны расхождения по карнизу, высоте цоколя, переплётам и дверям. Контактная сеть, реальная отделка перрона и освещение ещё требуют работы. Ближняя геометрия может исчезать при переключении слоёв.

### Проверка фасада Харовской со стороны путей

[Macs24, Kharovskaya railway station 2013](https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg), 15 августа 2013 года, [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/). [Оригинал 3792 × 2007](https://upload.wikimedia.org/wikipedia/commons/4/45/Kharovskaya_railway_station_2013.jpg), SHA-256 `1fec3ebf61a7e4551cd2119b73cd2b14ea3d08162944c79206404ae06efc97b3`. По снимку вручную размечены оконные проёмы, двери, вывеска, фронтоны, цоколь, карниз и прутки. Фото не встраивалось в материалы. Картографическая основа проекта © участники OpenStreetMap, ODbL 1.0.

Камера получена по трём вершинам фронтонов и центрам шести окон исходной модели. При сравнении она зафиксирована. EXIF подтверждает 21 мм. Ширина кадра 21,726 мм рассчитана по шагу сенсора при допущении, что после кадрирования масштаб пикселей сохранился. Центр проекции принят по центру кадра, высота глаза Z = 2,30 м в UE. В файле нет GPS. Кроп, дисторсия и положение камеры точно неизвестны. Снимок 2013 года не подтверждает современное состояние здания.

Решётки видны на окнах 3–5 и 10–11 слева. На каждом различимы четыре вытянутые петли и пять связей на средней высоте. Толщина, глубина, сечение, крепёж и покрытие оценены. Для 40 прутков среднеквадратическая ошибка проекции составляет 29,60 пикселя. Отдельно для рисунка после приведения к ширине каждого проёма горизонтальная ошибка составляет 1,47 пикселя. По семи контрольным центрам, не участвовавшим в подборе камеры, ошибка осталась 45,63 пикселя. Наиболее заметно расходится вершина центрального фронтона, на 93,89 пикселя. Это проверка геометрии P35M вне UE. Геодезическое совпадение и актуальность фасада требуют дополнительных измерений.

[Камера 2013](Kharovsk/Grilles/Camera.json) · [Центры](Kharovsk/Grilles/Centers.csv) · [Откосы](Kharovsk/Grilles/Reveals.csv) · [Углы](Kharovsk/Grilles/Reprojection.csv) · [Кромки](Kharovsk/Grilles/Edges.csv)

## Проверки и стоимость

- Экспорт на GCC 14 и Clang 19 совпал побайтно. В city_39 все байты сохранились. В detail_39 только вставка в MI66 и перенумерация последующих индексов. Существующие вершины сохранены. Было 160 975 вершин, 86 272 треугольника и 6 830 688 байт. Стало 167 215 вершин, 89 392 треугольника и 7 092 768 байт. В одном окне 624 треугольника. Без дополнительных материалов, секций и источников света. Стоимость Nanite, GPU и стриминга в UE пока неизвестна.
- [Зазоры](Kharovsk/Grilles/Grilles.csv) до переплётов от 27,47 мм, снизу 17,5 мм, сверху 37,5 мм. На 360 внутренних стыках расстояние до соседнего профиля ≤0,00223 мм, на 30 торцах до откосов ≤0,01187 мм. При допуске 0,020 мм обнаружены только предусмотренные контакты, без сквозных пересечений и наложений площадей. Проверяются фактические треугольники city_39 и detail_39.
- Сохранились 765 сечений колеи, 153 отметки платформы, 616 креплений, семь фонарей и 2 468 контактов CityWalls на 221 плитке. Граф содержит 299 дорог. Байтам world.json и исходным позициям зданий правки не понадобились. Другие районы этим тестом не подтверждены.

## Повторение

Из unreal после RestoreData. Нужны C++20, Python, NumPy и Pillow. Пара до решёток строится из версии с исправленным перроном. Для проверки всей сети подготовить Saved/Porches/After через Tests/Porches.cpp. Для сверки EXIF добавить к StationFacade.py параметр --photo с путём к оригиналу.

```sh
mkdir -p Saved/Base46
git show 961805f:unreal/Tests/KharovskStation.cpp > Saved/Base46/Station.cpp
git show 961805f:unreal/Source/PosadkaBake/Private/P35KharovskStation.h > Saved/Base46/P35KharovskStation.h
g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private Saved/Base46/Station.cpp -o Saved/Old
g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private Tests/KharovskStation.cpp -o Saved/New
Saved/Old Content/PosadkaData/meshes Saved/Plain
Saved/New Content/PosadkaData/meshes Saved/Steel
python3 -B Tests/StationFacade.py --meshes Saved/Steel/After --out Saved/Facade
python3 -B Tests/StationGrilles.py --before Saved/Plain/After --after Saved/Steel/After --out Saved/Facade
python3 -B Tests/StationRegression.py Saved/Plain/After Saved/Steel/After --porches Saved/Porches/After
python3 -B Tests/StationFasteners.py Saved/Steel
python3 -B Tests/StationClearance.py Saved/Steel Saved/Porches/After
for id in a b
do
  folder=Plain
  if [ "$id" = b ]; then folder=Steel; fi
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "Saved/$folder/After" --id "steel-$id" --width 1138 --samples 24 --facade Saved/Facade/Camera.json --views grille wing facade
done
python3 -B Tests/GrilleBoard.py
```

На Windows подготовить оба модуля, запечь город, запустить свободную поездку и проверить переход ближнего слоя на пути от дороги 46 к станции. Из корня проекта выполнить команды из [проверки перрона](KharovskStation.md). Проверить отсутствие мерцания от теней и вертикальных рам в движении, днём и в сумерках. Сравнить проёмы при косом взгляде с перрона. Перед правкой планировки получить актуальную съёмку с координатами.
