# Стадион у улицы Ленина

Внутри контура футбольного поля убраны 18 берёз, пять елей, восемь кустов и 5 376 пучков высокой травы. Это фильтр при расстановке. Сохранены исходные данные мира, предыдущие 48 переносов, дорожный граф и камера. [Список](Kharovsk/Pitch/Removed.csv) содержит исходные индексы и расстояния до обеих границ в метрах, внутри знак отрицательный.

![Одинаковые камеры Blender Cycles](Kharovsk/Pitch/Field.jpg)

Четыре [пары](Kharovsk/Pitch/Pairs.json) из P35M и P35F, Blender 4.3.2 Cycles CPU, 688×387 по 24 выборки. Взяты деревья Near до 245 м и объединение пяти остановок. 5 593 656 → 4 351 688 треугольников в этом фрагменте Blender. Пока сохранены старые ворота и покрытие. Условные материалы, без Nanite, ветра, сжатия текстур и расчёта времени кадра UE.

## Основание и пробелы

[Контур 232434576 v2](https://www.openstreetmap.org/way/232434576/history), 16.03.2017, из k.osm. [26 контрольных узлов](Kharovsk/Pitch/PitchNodes.csv) переведены в существующие метры мира через привязку по 28 перекрёсткам. Медиана расстояния до старого овала 4,894 м, максимум 11,362 м. Это расхождение двух моделей. Независимой съёмки и подтверждения современного состояния стадиона нет. Данные карты © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.

[Исходные контакты](Kharovsk/Pitch/Before.csv) разобраны по [стволам](Kharovsk/Pitch/RootSurvey.csv) и [граням](Kharovsk/Pitch/RootFaces.csv). Из 57 исчезли все 21 на старой площадке. [Осталось 36](Kharovsk/Pitch/TreeResidual.csv), в том числе 13 на твёрдых покрытиях с запросами коллизий, пять на декоративных основаниях и оградах, 12 у ручья и шесть у Кубены. Три контакта с плоскостью реки ниже грунта. Проверка отрезков и капсул в исходной геометрии не моделирует все особенности Chaos.

![Диагностика исходной сцены Blender](Kharovsk/Pitch/RootContacts.jpg)

## Стоимость и регрессии

- 50 901 → 50 878 деревьев. Опад в материале земли получает 103 879 записей вместо 103 927 в том же RGBA8 объёмом 2 МиБ. [214 294 проверки SPIR-V](Kharovsk/Pitch/Dispatch.csv) на SwiftShader. Шейдер и число чтений не менялись.
- На пяти остановках 16 566 → 11 190 пучков, все внешние записи совпали вплоть до порядка. [Выгрузка](Kharovsk/Pitch/ForestResidency.csv) на 19 377 дорожных позициях и 46 060 точках сетки без пропущенных крон. Пик на дорогах 9 177 экземпляров.
- GCC и Clang 19 прошли Flora, GroundStream, NorthGrass, ForestRange и ForestResidency. Дополнительно проведены проверки санитайзерами. Проверка северного участка сохранила все 687 посадок и прежние результаты.

## Повторение из unreal

После RestoreData и выгрузок деревьев из предыдущих этапов запустить следующие команды. Для RootSurvey нужны предыдущие таблицы четырёх групп перемещений в Saved/ShrubRun и выгрузка северного конца улицы. Для рендеров см. команды в Tests/StadiumPreview.py.

```bash
d=Saved/Pitch
python3 -B Tests/PitchSurvey.py --out "$d"
python3 -B Tests/ForestCells.py --before-pitch --out "$d/Before"
python3 -B Tests/ForestCells.py --before-walk --out "$d"
cp Saved/ShrubRun/{TreeMoves,YardMoves,BranchMoves,ShrubMoves}.csv "$d"
cp Docs/Handoff/Kharovsk/Pitch/Before.csv "$d/Before/TreeResidual.csv"
cp "$d"/*Moves.csv "$d/Before/"
python3 -B Tests/RootSurvey.py --sites "$d/Before/Sites.csv" --out "$d" --end Saved/NorthEnd
python3 -B Tests/TreeStream.py --before-walk --out "$d" --end Saved/NorthEnd
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
for flag in --json --before-pitch; do
  "$d/Flora" Content/PosadkaData/runtime/flora.bin "$flag" -531 -26 -590 -47 -590 -17 -472 -10 -472 -40 "$d/$flag.json"
done
python3 -B Tests/PitchCheck.py --out "$d"
python3 -B Tests/ForestDispatch.py dxc "$d" --historical-lookup
```

Windows UE 5.6 после пересборки через Prepare.ps1 с -Smoke -Car vaz2114. На координатах X −530 м, Y −27 м проверить появление и выгрузку кустов, травы, опада и капсул при двух подъездах, смене LOD и перезапуске. Повторить [Shots](../../Shots.md). Проверка UE и RX 6600 остаётся открытой.
