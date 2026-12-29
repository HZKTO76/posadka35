# Харовск · четыре ели у профлиста

Ветка `codex/ue56-fence-trees` от `5234862`. В обоих столбцах одна и та же новая [ограда](FenceProfile.md). Меняются положения елей, привязанные к ним коллизии стволов и карта опада. Координаты и номера экземпляров сохранены в [таблице движений](Kharovsk/FenceTrees/BranchMoves.csv). Количество деревьев и мешей прежнее. Места выбраны по геометрии проекта, без натурной привязки деревьев. Картографическая основа © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.

![Ели на участке 34](Kharovsk/FenceTrees/Branches.jpg)

[Камеры 34](Kharovsk/FenceTrees/Pairs.json). Blender Cycles 4.3.2 по P35M, статичный ветер, сухое приближение материалов. Узкий зелёный фрагмент в первом виде справа принадлежит кусту nature_0 №2. При проверке лучами он оказался ближе к камере, чем лист. Нужна отдельная правка кустов.

![Хвоя у пролёта 23 участка 15](Kharovsk/FenceTrees/Needles.jpg)

[Камеры 15](Kharovsk/FenceTrees/Needles.json). В движке видимость, коллизии, компрессия альфы, тени, Nanite и ветер ещё не проверялись.

## Что проверено

- Участок 34. На [реальных гранях MI61 и MI79](Kharovsk/FenceTrees/BranchCenters.csv) 3 172 точки пересечения в четырёх сочетаниях экземпляра и LOD. На двух остальных дальностях и после правки учтены также плоскости с хвоей. Номера елей 4, 2 и 6. [Минимальные шаги по нормали](Kharovsk/FenceTrees/BranchSteps.csv) на сетке 1 см составили 1,20, 1,38 и 1,98 м. Минимальный просвет с запасом 4 см на ветер равен 20,29 см.
- Участок 15. У ели №3 древесина не задевала лист. Для MI62 пересекали плоскости с листом и брали по 17 проб исходной альфы на отрезок пересечения. [Следы хвои](Kharovsk/FenceTrees/NeedleWitness.csv) при пороге 0,33 на mip 0 обнаружены в 195 из 195 положений до правки, 0 после. Три LOD, статика и 64 фазы ветра с шагом 0,125 с. Сдвиг на 55 см оставлял ствол в пределах горизонтальной проекции кроны соседней берёзы №11. [Поиск на сетке 10 см](Kharovsk/FenceTrees/NeedleStep.csv) дал сдвиг на 1 м к −X и 2,30 м к +Y без выхода из C3. Расчётный зазор кроны с ближайшим стволом 11,4 см.
- На всех [12 сетках](Kharovsk/FenceTrees/BranchProof.csv) число пересекающихся пар треугольников с окружением 24 917 → 0, после правки учтён ход ветвей 4 см. [Опора на city_11 и city_25](Kharovsk/FenceTrees/BranchStream.csv) с погружением начала ствола на 5 см. [Повторная проверка оград](Kharovsk/FenceTrees/Contacts.csv) охватывает 18 деревьев. Кусты в этот расчёт не входят.
- [Все 50 901 дерево](Kharovsk/FenceTrees/TreeRuntime.csv) проверены по позициям из C++. Сохранены шесть ранних переносов, 19 исправлений крыш и 13 дворов. После четырёх новых переносов по проверенным крышам по-прежнему ноль попаданий стволов. 57 других контактов низких поверхностей вне этих целей неизменны. [Повторные пробы грунта](Kharovsk/FenceTrees/Dispatch.csv) через DXC и программный Vulkan, 214 397 точек. Проверки NorthGrass и SpruceBudget пройдены.

## Повторение

Из unreal с данными [ограды](FenceProfile.md) и [дворов](TreeYard.md). Сохранить исходную карту дворов из `5234862`. Для установки из исходников подготовить каталоги из предыдущих документов и при необходимости передать те же пути параметрами.

```sh
d=Saved/FenceFinal4
mkdir -p "$d"
cp Saved/TreeYard/TreeMoves.csv Saved/TreeYard/YardMoves.csv "$d/"
for name in FenceBranches BranchHits NeedleWitness TreeStream
do
  python3 -B Tests/$name.py --out "$d" --near Saved/SpruceCollar/Near --train Saved/Precision/P5 --station Saved/Entry/HEAD/After --porches Saved/North/Porches/After --end Saved/VergeCheck --paths Saved/North/Lanes/Paths.csv
done
cmp "$d/PosadkaTreeFence.h" Source/Posadka35/PosadkaTreeFence.h
cmp "$d/t_tree_cells.png" Content/Python/Forest/t_tree_cells.png
python3 -B Tests/FenceContacts.py Saved/Fences --near Saved/SpruceCollar/Near --out "$d/Contacts.csv"
python3 -B Tests/ForestCells.py --out "$d"
python3 -B Tests/ForestDispatch.py dxc "$d"
```

Визуальная проверка по командам Tests/FenceFixPreview.py. Для Windows из корня выполнить `.\unreal\RestoreData.ps1`, `.\unreal\Prepare.ps1 -Engine $env:UE_ROOT -Smoke -Car vaz2114` и [Shots](../../Shots.md). В UE проверить ветки на просвет в обоих дворах с ветром, при ручной смене LOD, уходе за границу загрузки и обратном въезде. Проверить след опада и трассировку ствола в обеих позициях.
