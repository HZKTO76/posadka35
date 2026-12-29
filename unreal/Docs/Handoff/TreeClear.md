# Харовск · деревья в контурах зданий

Ветка `codex/ue56-tree-clearance` от `3c52a41`. При создании ISM перенесены 17 елей и две берёзы, у которых ствол проходил сквозь кровлю или перекрытие. Коррекция применима только при совпадении типа и трёх исходных координат. Масштаб, разворот, количество деревьев и владельцы плиток сохранены. Пересчитана подстилка в MI78 по результату той же функции. Контуры зданий, коллизия дорог и world.json не менялись.

![Положение деревьев до и после, Blender Cycles](Kharovsk/TreeClear/Trees.jpg)

[Параметры четырёх пар](Kharovsk/TreeClear/Pairs.json). Семь примеров из 19, Blender Cycles 4.3.2 по P35M, 720×405, 24 отсчёта. Один свет и камеры в каждой паре. Сухой грунт, нет ветра, фильтрации UE, BC и TSR. Геометрия и материалы домов на этих улицах ещё требуют детализации.

![План в масштабе проекта](Kharovsk/TreeClear/TreePlan.png)

## Что известно о местах

- [Атлас всех переносов](Kharovsk/TreeClear/TreeAtlas.png), [таблица по девяти плиткам](Kharovsk/TreeClear/TreeTiles.csv), [ячейки сверки до и после](Kharovsk/TreeClear/TreeDistricts.csv). Исходные случаи относятся к A1, B1, C1, D1, D3 и полосе за границей прежней схемы. Четыре дерева сместились за её рамку, оставаясь в исходных участках стриминга.
- [Сверка контуров](Kharovsk/TreeClear/TreeBuildings.csv) по [исходной проекции](KharovskScale.md). Из геометрии проекта выделены 12 групп стен и две малые кровли. Для пяти зданий и шести деревьев однозначно сопоставлены четыре угла по локальной карте OSM, максимальная разница по каждому зданию от 0,039 до 0,067 м. Даты редакций контуров 12 и 14 июня 2019 года и 12 апреля 2022 года. Это контроль переноса из исходной карты. Натурная точность, нынешний вид зданий и позиции отдельных деревьев не установлены. Для дома возле ели №86 точного соответствия нет. © [Участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.
- [Переносы на 4,16–13,70 м](Kharovsk/TreeClear/TreeMoves.csv) выбраны на сетке 10 см по форме дорог, стволов, декора и крон с запасом на ветер. Минимальный зазор между проекцией кроны и покрытием 5,77 м. Опора на MI78 на глубине 5 см. Размещение растительности художественное.

## Проверки

- [Изначальные пересечения](Kharovsk/TreeClear/Roofs.csv) и [повторный поиск](Kharovsk/TreeClear/TreeRuntime.csv) по результату PosadkaForest::Place. В 84 922 входных экземплярах сохранились восемь прежних исключений и шесть переносов. Повторное применение ничего не перемещает. Просканированы 50 901 ствол и грани MI65, 68, 70 основного слоя с нормалью по вертикали более 0,5, удвоенной площадью более 1 м², пересечением выше 1,6 м над началом ствола. Было 19 подтверждённых пересечений с крышами, стало 0. В [остаточном списке](Kharovsk/TreeClear/TreeResidual.csv) есть низкие площадки, изгороди и стойки. Эти случаи требуют отдельной проверки.
- [53 проверки](Kharovsk/TreeClear/TreeProof.csv) на трёх уровнях елей и одной сетке берёз. До переноса 44 787 пересекающихся пар треугольников с окружением, из них 24 220 на ближнем уровне. После 0 при запасе 4 см для ели и 9 см для берёзы. Это сумма по отдельным сеткам. На [16 елях вдоль проезда](Kharovsk/TreeClear/Clearance.csv) в 3 733 положениях трафика 6 и 7 запас после интерполяции и ветра не меньше 70 см. [Повторный контроль опоры](Kharovsk/TreeClear/Support.csv) для 31 862 елей.
- [Стриминг](Kharovsk/TreeClear/TreeStream.csv). Все 19 корней внутри своих плиток, минимальный запас 0,2024 м. Оценка запаса одновременной загрузки с опорным грунтом от 110 м. Приближение со стороны края гарантирует видимость по загрузке лишь с 318,2 м при дальней границе отсечения 390 м. Возможно внезапное появление дальних деревьев. [Оценка стоимости](Kharovsk/TreeClear/Budget.csv) по пяти точкам и кругу 390 м не изменилась с предыдущей проверки. В 05_forest 1 028 284 треугольника елей, у максимума сетки 4 186 920 до отсечения камерой. Установка позиций проверяет до 19 записей один раз при создании экземпляра.
- В контрольной таблице для 133 участков без имени декора теперь отдельные ключи. GCC и Clang получили одинаковые Sites.csv. [214 392 пробы MI78](Kharovsk/TreeClear/Dispatch.csv) на SwiftShader прошли с новой таблицей, 27 895 удалённых точек имеют нулевую маску. Это программная проверка HLSL.

## Повторение

Из unreal подготовить [грунт](ForestFloor.md) и [край дороги](NorthEnd.md), оставить P35M в указанных каталогах. Для наложения на карту нужны входы [сверки масштаба](KharovskScale.md). Запускать в этой ревизии, для сохранения предыдущего вида извлечь исходную таблицу отдельно.

```sh
d=Saved/TreeClear
mkdir -p "$d" Saved/SoilPreview
git show 3c52a41:unreal/Content/Python/Forest/t_tree_cells.png > Saved/SoilPreview/t_tree_cells.png
python3 -B Tests/ForestCells.py --out "$d"
python3 -B Tests/ForestDispatch.py dxc "$d"
for t in TreeRoofs TreeMove TreePlan TreeStream
do
  python3 -B Tests/$t.py --out "$d" --near Saved/SpruceCollar/Near --train Saved/Precision/P5 --station Saved/Entry/HEAD/After --porches Saved/North/Porches/After --end Saved/VergeCheck --paths Saved/North/Lanes/Paths.csv
done
cmp "$d/TreeMoves.h" Source/Posadka35/PosadkaTreeMoves.h
python3 -B Tests/SpruceClearance.py Saved/SpruceCollar --sites "$d/Sites.csv" --porches Saved/VergeCheck/After --out "$d/Clearance.csv" --wpo .04
python3 -B Tests/SpruceBudget.py Saved/SpruceCollar --sites "$d/Sites.csv" --edge "$d/Edge.txt" --out "$d/Budget.csv"
python3 -B Tests/SpruceSoil.py --sites "$d/Sites.csv" --out "$d/Soil" --coverage "$d/Clearance.csv" --near Saved/SpruceCollar/Near --train Saved/Precision/P5 --station Saved/Entry/HEAD/After --porches Saved/North/Porches/After --end Saved/VergeCheck --paths Saved/North/Lanes/Paths.csv
```

Для сравнения выполнить команды в Tests/TreePreview.py. На Windows запустить `.\unreal\RestoreData.ps1`, `.\unreal\Prepare.ps1 -Engine $env:UE_ROOT -Smoke -Car vaz2114`, затем [Shots](../../Shots.md). В Smoke добавлены проверки размера текстуры и переноса ели №86 в загруженном ISM. Нужен объезд 19 точек, проверка коллизии стволов и отсутствия старой опоры, переходов на 310–390 м и теней на крышах, замер на RX 6600. UE пока не запущен.
