# Харовская · фрамуги и нижние перекладины 11 окон

Ветка `codex/ue56-station-transoms` от `9106c67`. Ячейка B3. В PosadkaBake переделаны 11 переплётов на фасаде со стороны путей. Для каждого проёма по двум углам его стекла построены тонкая нижняя перекладина и широкая фрамуга с выступающим штапиком. У профилей есть толщина и фаски. Обе детали опираются на откосы. Убрано совпадение плоскостей с вертикальными стойками. На центральном проёме сохранена ширина 1,90 м, на остальных около 1,45 м.

![Итоговое сравнение W10 и W11 с исходными окнами](Kharovsk/Transoms/Combined/right_wing.jpg)

Сравнение от перрона из PR 46 до этой версии, включая [пять решёток](StationGrilles.md). Ещё ракурсы — [центральное окно](Kharovsk/Transoms/Combined/central.jpg), [левая группа](Kharovsk/Transoms/Combined/grille.jpg), [общий вид](Kharovsk/Transoms/Combined/facade.jpg).

Только изменение переплётов относительно PR 48 — [W4](Kharovsk/Transoms/grille.jpg), [W6](Kharovsk/Transoms/central.jpg), [W10 и W11](Kharovsk/Transoms/right_wing.jpg), [весь фасад](Kharovsk/Transoms/facade.jpg). Сцены из реальной геометрии проекта P35M. Blender 4.3.2 Cycles, 48 отсчётов на [центральном и правом ракурсах](Kharovsk/Transoms/Close.json), 24 на [остальных](Kharovsk/Transoms/Pairs.json). Камера и освещение совпадают в каждой паре. Это диагностические рендеры вне UE.

## Точность и границы проверки

[Фото Macs24 от 15.08.2013](https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg), [CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/). Использовано для измерений и сверки. В репозитории только собственная геометрия, таблицы и рендеры. Картографическая основа © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.

По [яркости в 11 проёмах](Kharovsk/Transoms/SashPhoto.csv) проверены две полосы. Медианы центров 33,41% и 65,23% высоты от низа. Толщина 2,56% и 8,52%. На проектной высоте 2,15 м приняты центры 718 и 1 402,5 мм, толщина 55 и 183 мм. Глубина профиля, штапик и покрытие оценены. Камера соответствует [привязке 2013 года](Kharovsk/Grilles/Camera.json). W7 частично закрыто соседним выступом. Положение и высота самих проёмов остались прежними.

| Вертикальная ошибка, 22 центра | Среднеквадратическая до → после | Максимум до → после |
|---|---:|---:|
| По высоте собственного проёма | 14,86 → 1,28 px | 23,88 → 2,74 px |
| В общей проекции фасада | 27,29 → 23,58 px | 40,19 → 35,23 px |

[Все измерения](Kharovsk/Transoms/SashProjection.csv) даны в пикселях исходного кадра 3 792 × 2 007. В предыдущей сетке сравниваются две крайние планки, лишняя средняя исключена из расчёта. Внутри окна измеряется только пропорция. На общей камере верхняя полоса стала ближе к снимку во всех окнах. Нижние планки по-прежнему выше, расхождение по ним увеличилось. Снимок использован и для подбора пропорций. Это не независимая геодезическая проверка. У фотографии нет GPS, современное состояние окон и размеры здания не установлены.

## Проверка сеток

- [Таблица исходных граней](Kharovsk/Transoms/SashTargets.csv). В city_39 изменены 66 треугольников и добавлены 374, всего 16 509. Добавлено 748 вершин, всего 26 373. P35M вырос с 1 116 348 до 1 147 764 байт. У 108 треугольников дуг StreetNormals проверена перенумерация. Остальные секции и весь detail_39 сохранены побайтно. Относительно PR 46 в двух слоях суммарно добавлено 3 494 треугольника, 6 988 вершин и 293 496 байт. Материалы и свет не добавлялись.
- [Отклонения от заданного сечения](Kharovsk/Transoms/SashError.csv) на экспорте ≤0,003 мм. [Расчётные просветы](Kharovsk/Transoms/SashClearance.csv) до вертикалей от 1,47 мм, до решёток от 10,49 мм. GCC 14 и Clang 19 дали идентичные P35M. Проверены порядок и направление граней, триангуляция фасок, координаты и свободный объём по двум плиткам.
- Результаты по 765 сечениям колеи, 153 отметкам платформы, семи фонарям и 616 креплениям сохранились. На 221 плитке 2 468 контактов CityWalls, набор совпадает с PR 46. Дорожный граф сохранён. 11 автономных проверок check_pursuit прошли, пять CSV совпали с Docs. Проезд в UE, Chaos, мерцание на расстоянии и время кадра остаются непроверенными.

## Повторение

Из каталога unreal после RestoreData с C++20, Python, NumPy, Pillow и Blender 4.3. Подготовить Saved/Porches/After по [инструкции крылец](Porches.md). Для проверки непосредственно по снимку добавить к StationSash.py параметр --photo с путём к оригиналу. Без параметра используются сохранённые координаты.

```sh
for commit in 961805f 9106c67
do
  d="Saved/$commit"
  mkdir -p "$d"
  git show "$commit:unreal/Tests/KharovskStation.cpp" > "$d/Station.cpp"
  git show "$commit:unreal/Source/PosadkaBake/Private/P35KharovskStation.h" > "$d/P35KharovskStation.h"
  g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private "$d/Station.cpp" -o "$d/check"
  "$d/check" Content/PosadkaData/meshes "$d"
done
g++ -std=c++20 -O2 -ISource/Posadka35 -ISource/PosadkaBake/Private Tests/KharovskStation.cpp -o Saved/check
Saved/check Content/PosadkaData/meshes Saved/SashCheck
a=Saved/961805f/After
b=Saved/9106c67/After
c=Saved/SashCheck/After
python3 -B Tests/StationFacade.py --meshes "$b" --out Saved/Facade
python3 -B Tests/StationGrilles.py --before "$a" --after "$b" --out Saved/Facade
python3 -B Tests/StationSash.py --before "$b" --after "$c" --out Saved/Sash
python3 -B Tests/StationRegression.py "$a" "$c" --grilles "$b" --porches Saved/Porches/After
python3 -B Tests/check_pursuit.py
for step in old intermediate new
do
  case "$step" in
    old) dir="$a"; first=steel-a;;
    intermediate) dir="$b"; first=steel-b;;
    new) dir="$c"; first=sash;;
  esac
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "$dir" --id "$first" --width 1138 --samples 24 --facade Saved/Facade/Camera.json --views grille wing facade
  blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/StationPreview.py -- --patch "$dir" --id "windows-$step" --width 1138 --samples 48 --views right_wing central
done
for mode in Transoms Combined
do
  python3 -B Tests/GrilleBoard.py --mode "$mode"
  python3 -B Tests/GrilleBoard.py --mode "$mode" --close
done
```

На Windows с UE 5.6 выполнить [подготовку и проезд](KharovskStation.md). Проверить коллизии основного слоя city, зазор между профилями и решётками в detail, пропадание на удалении и тени в движении. Снять те же ракурсы, замерить стриминг и GPU на RX 6600. Дальше проверить двери, [четыре пояса карниза и контраст цоколя](Kharovsk/Transoms/Cornice.csv). Нужны новые датированные виды фасада и противоположной стороны здания. Ячейка B3 остаётся частично обследованной.
