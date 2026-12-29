# Октябрьская площадь · дорожки и площадка

На 340 треугольниках MI70 в city_15 росли девять деревьев. За край прохода также выходили низкие ветви ели. В UE при загрузке сохранены виды, масштаб и повороты каждого из десяти деревьев. Они сдвинуты на 3,77–15,90 м в пределах detail_15. Биологические виды и конкретное размещение на местности ещё требуют проверки. Объекты карты © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Источник границ площади, парковки, скейт-площадки и пешеходной зоны указан в [Walk](Walk.md).

![Октябрьская площадь. Четыре пары из Blender](Kharovsk/Square/Square.jpg)

[Камеры и входы](Kharovsk/Square/Pairs.json) · [Координаты](Kharovsk/Square/SquareMoves.csv) · [Зазоры](Kharovsk/Square/SquareClear.csv) · [Древесина](Kharovsk/Square/SquareWood.csv) · [Трава](Kharovsk/Square/SquareGrass.csv) · [Проверка шейдера](Kharovsk/Square/Dispatch.csv). Blender 4.3.2 Cycles, 768 × 432, 24 выборки, одинаковые камеры, наклонный свет и вспомогательная подсветка в каждой паре. Использованы игровые P35M, два состояния P35F и карта опада. Ограды и прочие фоновые объекты берутся из исходной выгрузки, ель имеет фиксированную детализацию Near. Ветра, BC-сжатия и переключения LOD нет.

* Через C++ проверены 84 922 исходные расстановки, 39 исключений, 54 ранее изменённых позиции и 10 новых. Сохранено 50 878 деревьев. При проверке кромок стволов число контактов с мощением уменьшилось с 1 070 до нуля. В призмах до высоты 2,25 м древесина перестала пересекать габарит прохода. Минимальный зазор между капсулой и мощением 1,012 м. У перенесённых крон до проезжей части не менее 0,605 м. Прежние девять берёз с отдельными низкими листьями вне этой десятки требуют проверки в движении. В соседних кронах допустимы касания листвы.
* При загрузке P35F проверяется совпадение шести исходных байтов. Сняты 1 925 растений в 33 блоках, сохранены 22 камня на покрытии. Вместе с добавками D1 осталось 5 405 924 позиции. Таблица исключений занимает 13 739 байт. В кадрах участков 8 702 → 6 850 экземпляров P35F, 3 138 407 → 2 734 395 треугольников. Карта опада 103 877 → 103 878 записей, 2 МиБ в RGBA8. Выполнены 214 293 пробы в SwiftShader. Для времени кадра нужны Win64 и RX 6600.
* Пределы проверки относятся к геометрии проекта. Покрытие, перепады у торцов и характерные детали спортивной площадки остаются открытыми. Для проверки UE после Prepare.ps1 с -Smoke -Play -Car vaz2114 подойти от площади и Ленинградской к точкам [5 и 26](KharovskPlaces.md). Повторить ночью и в дождь. Проверить просветы, траву на кромке, ветер и столкновения. Снять stat GPU, stat RHI и stat Unit.

## Повторение

Из unreal после [Walk](Walk.md), [WaterFlora](WaterFlora.md), экспорта оград и ели. Требуются промежуточные файлы предыдущих этапов. Для более поздней ревизии с новым берегом использовать --before-bank у второго вызова ForestCells и у TreeStream.

```sh
d=Saved/SquareRender
python3 -B Tests/ForestCells.py --before-square --out "$d/Before"
python3 -B Tests/ForestCells.py --out "$d"
cp Saved/Walk/{TreeMoves,YardMoves,BranchMoves,ShrubMoves,WalkMoves}.csv "$d"
python3 -B Tests/SquareTrees.py --out "$d"
python3 -B Tests/TreeStream.py --out "$d" --end Saved/NorthEnd --train Saved/CabFinal/Mechanism
python3 -B Tests/ForestDispatch.py dxc "$d"
g++ -std=c++20 -O2 -ISource/Posadka35 Tests/SquareGrass.cpp -o "$d/SquareGrass"
"$d/SquareGrass" Content/PosadkaData/runtime/flora.bin "$d/Removed.csv"
python3 -B Tests/SquareGrass.py --out "$d" --removed "$d/Removed.csv"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --before-square -220 -78 -202 -131 "$d/Before/Flora.json"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -220 -78 -202 -131 "$d/Flora.json"
for stage in Before After; do
    src="$d"
    if [ "$stage" = Before ]; then src="$d/Before"; fi
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/SpruceCollar/North/After.txt --edge Saved/SpruceCollar/Compare/Edge.txt --spruce-meshes Saved/SpruceCollar/Final/Near --walk "$d" --square --soil "$stage" --meadow "$src/Flora.json" --tree-cells "$src/t_tree_cells.png" --width 768 --samples 24 --instances 93 --ev .15 --out "$d/Final/$stage"
done
python3 -B Tests/SquarePreview.py "$d/Final"
```

### Проверка травы на кромках

[Пересечения с мощением](Kharovsk/Square/SquareEdges.csv) измерены на исходных P35F и P35M до отсечения прозрачных участков травы и применения ветра. У каждого из 1 925 убранных растений найдено пересечение с MI70. На них пришлось 517 560 контактов рёбер с треугольниками. У 22 оставленных камней контактов не обнаружено. Ещё у 255 растений с корнями за границей мощения краевые плоскости пересекают покрытие в 17 338 точках. Их оставили, чтобы сохранить траву вдоль дорожки. Видимая часть листьев и колебания на ветру требуют проверки в UE.

Для повторения из unreal после RestoreData выполнить `python3 -B Tests/SquareEdges.py --out Saved/SquareRender`.
