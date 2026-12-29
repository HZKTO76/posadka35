# Ручей и пути · перенос растений

![Три пары в Blender](Kharovsk/BankSites/BankSites.jpg)

[Переносы](Kharovsk/BankSites/BankMoves.csv) · [Просветы](Kharovsk/BankSites/BankClear.csv) · [Оставшееся касание](Kharovsk/BankSites/BankResidual.csv) · [Параметры кадров](Kharovsk/BankSites/Pairs.json)

В 16 секциях ручья после [подгонки MI167](StreamFit.md) десять стволов и девять кустов имели центры в открытой воде. Ещё два куста стояли на балласте MI75 у железнодорожного моста. У двух деревьев центр оставался на суше, но кору пересекала вода.

Изменено 22 позиции. Виды, размеры, повороты и исходные плитки сохранены. Сдвиг по горизонтали 0,67–13,29 м, медиана 3,84 м. Ель №3 из detail_33 перенесена на 0,67 м из-за 64 касаний до 28,38 см вглубь открытой воды. Берёза №16 из detail_139 сохранена. Центр на 43,39 см за берегом, два пересечения коры заходят в воду примерно на 12 мм в плане и до 1,55 мм над грунтом. Линия берега для этих оценок приближена по контакту MI167 и MI78. Для новых мест проверена вся полоса MI167, включая утопленные края.

Подбор перебирает точки с шагом 10 см в радиусе 15 м от исходных мест. Положение оси на 5 см ниже MI78. Минимальное покрытие нижних вершин грунтом 120 мм. У новых позиций расстояние от капсулы до проекции воды не менее 343 мм, от проекции кроны с запасом на ветер до дороги не менее 201 мм, до соседней кроны не менее 211 мм. Проверены треугольники всех трёх уровней детализации елей с запасом на движение листвы. Смещения ветром в игре требуют отдельной проверки.

GCC и Clang 19 подтвердили 84 922 входных экземпляра, 39 прежних исключений, 64 прежних смещения и 22 новых. Из 84 883 оставшихся деревьев и кустов в открытой воде нет ни одного центра. На балласте в радиусе 23 м от пересечения центров также нет. Из 50 878 деревьев только указанная берёза сохраняет краевое касание. В таблице подстилки 103 878 → 103 882 записи при прежних 2 МиБ RGBA8. У TreeStream остаются 12 контактов на исходных секциях города. Для фактической воды после подгонки ориентироваться на BankRuntime и BankResidual.csv.

## Повторение

Из unreal после [площади](Square.md), [ручья](StreamFit.md), [травы](WaterFlora.md), сборки станционных мешей и елей. Для повторения площади использовать `--before-bank` на втором вызове ForestCells и на TreeStream. Понадобятся восстановленные P35M и 16 секций из StreamFit/After. Переменная s указывает на папку этого экспорта с StreamPlants.csv, w на папку с AfterFlora.json. В контрольном прогоне использовалась общая папка Saved/StreamVerify.

```sh
d=Saved/Bank
s=Saved/StreamFit
w=Saved/WaterFlora
python3 -B Tests/ForestCells.py --before-bank --out "$d/Before"
cp Saved/SquareRender/{TreeMoves,YardMoves,BranchMoves,ShrubMoves,WalkMoves,SquareMoves}.csv "$d"
cp "$d/"*Moves.csv "$d/Before"
python3 -B Tests/BankSites.py --stream "$s" --end Saved/NorthEnd --train Saved/Cab/Mechanism --sites "$d/Before/Sites.csv" --out "$d"
cmp "$d/PosadkaTreeBank.h" Source/Posadka35/PosadkaTreeBank.h
python3 -B Tests/ForestCells.py --out "$d"
python3 -B Tests/TreeStream.py --before-bank --out "$d/Before" --end Saved/NorthEnd --train Saved/Cab/Mechanism
for name in TreeStream TreeRuntime TreeResidual; do
    cmp "$d/Before/$name.csv" "Saved/SquareRender/$name.csv"
done
python3 -B Tests/TreeStream.py --out "$d" --end Saved/NorthEnd --train Saved/Cab/Mechanism
python3 -B Tests/BankRuntime.py --stream "$s" --out "$d" --end Saved/NorthEnd --train Saved/Cab/Mechanism
for stage in Before After; do
    src="$d"
    if [ "$stage" = Before ]; then src="$d/Before"; fi
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/StreamPreview.py -- "$s" --width 720 --samples 32 --stream-flora "$w/AfterFlora.json" --bank "$d" --bank-stage "$stage" --sites "$src" --folder Detail
done
python3 -B Tests/BankBoard.py "$d" --folder Detail
```

## Ограничения

Три пары Detail/BankSites.jpg получены по игровым P35M и 15 994 экземплярам P35F в Blender 4.3.2 Cycles на CPU, 720 × 405, 32 отсчёта. В обеих колонках по 4 180 229 треугольников, включая 2553 треугольника подогнанной воды в кадрируемой части города. Геометрия, освещение и камеры совпадают, меняются только размещения растений и маска подстилки. Первые две камеры повторяют StreamFit, третья направлена на берёзу у Ленина. Материал воды Glass, отражения и освещение приблизительны. Источник карт © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Позиции растений процедурные. Соответствие отдельных деревьев реальной местности не подтверждено.

В UE 5.6 на Windows предстоит проверить переходы LOD и загрузку на границах плиток, коллизии, тени, отражения, погоду и ветер. Не измерено время кадра на RX 6600. На близком плане видны угловатые основания берёз, на левом пути местами перекрыты шпалы. Проработка этих мешей и профиля мостов остаётся отдельной задачей.
