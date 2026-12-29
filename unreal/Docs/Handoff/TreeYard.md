# Харовск · деревья в жилых дворах

Ветка `codex/ue56-tree-yards` от `0dfd761`. Выведены из пересечений с дворовыми объектами восемь берёз и пять елей. Сохранены остальные экземпляры, участки стриминга, размеры, ориентация, предыдущие исправления у дорог и крыш. Подстилка в MI78 перестроена по фактическим позициям C++. Дома, проезды, ограды и уличная мебель не передвигались.

![Снимки дворов до и после в Blender](Kharovsk/TreeYard/Yards.jpg)

[Четыре пары с одинаковых камер](Kharovsk/TreeYard/Pairs.json), Blender Cycles 4.3.2 по P35M, 720×405, 20 отсчётов, одинаковое освещение, 38 м для деревьев и 18 м для травы. На втором участке трава отсутствует в исходных ячейках. Двустороннее отображение исходных листов ограды в диагностических кадрах может отличаться от отсечения в движке. На крупных планах особенно заметны плоская ограда без стоек и угловатый комель берёзы.

![Координаты и препятствия](Kharovsk/TreeYard/YardPlan.png)

## Покрытие и предел точности

- [По участкам](Kharovsk/TreeYard/YardCells.csv) два дерева в A1, два в B1, три в C2, три в C3, одно в D2 и два за рамкой. Назначение деталей определено по P35M. Это не инвентаризация реальных дворов. Нужны актуальные наземные виды. Основа карты © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.
- [13 целей](Kharovsk/TreeYard/YardTargets.csv) включают девять вертикальных преград, три штакетника с непрозрачными точками маски MI80 на mip 0 и надземные трубы. Критерий для вертикальных поверхностей учитывает высоту над MI78 более 15 см. [До](Kharovsk/TreeYard/YardBefore.csv) 74 записи на 70 деревьях, [после](Kharovsk/TreeYard/YardAfter.csv) 57 на 57. Остальные записи побайтно прежние. В их числе контакты с низкими поверхностями и масками. Это проверка геометрии без оценки видимости из машины.
- [Смещения](Kharovsk/TreeYard/YardMoves.csv) от 2,48 до 14,23 м. Для берёзы №12 на участке 15 выбрано 3,51 м вместо 27,13 м после проверки пространства над низкими объектами. Учитывались высота и реальные грани, запас на ветер, стволы, ось и покрытие дорог. Минимальный запас к покрытию 27,33 см. [23 сетки](Kharovsk/TreeYard/YardProof.csv) вместе давали 7 576 пар треугольников с окружением, после 0 при запасе 4 см у ели и 9 см у берёзы. [Запас загрузки](Kharovsk/TreeYard/YardStream.csv) и [все 32 коррекции](Kharovsk/TreeYard/TreeStream.csv) требуют проверки в движке на дальнем плане.
- Полный повторный проход [по крышам](Kharovsk/TreeYard/TreeRuntime.csv) по-прежнему даёт 0. Проверены 84 922 исходных экземпляра, восемь исключений, 38 перемещений с учётом первых шести. GCC и Clang дали одинаковые координаты. 50 901 ствол совпал с таблицей грунта, [214 399 проб SwiftShader](Kharovsk/TreeYard/Dispatch.csv). Расчёт травы на Молодёжной сохранил все 687 записей. Нет новых треугольников и материалов. До 13 дополнительных сравнений при создании дерева.
- Дополнительно прошли ClipTerrain и 12 программ check_pursuit.py с GCC. Пять CSV совпали с Docs. В UE этот маршрут не запускался.

## Повторение

Из unreal подготовить данные [северной дороги](NorthEnd.md) и [предыдущего перемещения](TreeClear.md). Сохранить Saved/TreeClear/Sites.csv, TreeMoves.csv и t_tree_cells.png из `0dfd761` до применения этой ветки. В проверке TreeStream ожидаются обе таблицы.

```sh
d=Saved/TreeYard
mkdir -p "$d"
cp Saved/TreeClear/TreeMoves.csv "$d/"
for t in TreeYard TreeYardCheck TreeStream TreeYardPlan
do
  python3 -B Tests/$t.py --sites Saved/TreeClear/Sites.csv --out "$d" --near Saved/SpruceCollar/Near --train Saved/Precision/P5 --station Saved/Entry/HEAD/After --porches Saved/North/Porches/After --end Saved/VergeCheck --paths Saved/North/Lanes/Paths.csv
done
cmp "$d/PosadkaTreeYard.h" Source/Posadka35/PosadkaTreeYard.h
python3 -B Tests/ForestCells.py --out "$d"
python3 -B Tests/ForestDispatch.py dxc "$d"
python3 -B Tests/check_pursuit.py
```

Камеры во втором блоке Tests/TreePreview.py. На Windows выполнить `.\unreal\RestoreData.ps1`, `.\unreal\Prepare.ps1 -Engine $env:UE_ROOT -Smoke -Car vaz2114` и [Shots](../../Shots.md). Выполнить объезд точек из таблицы, проверить коллизию перенесённых стволов, видимость штакетника и дальние переходы. Замеры на RX 6600 и проверка UE остаются открытыми.
