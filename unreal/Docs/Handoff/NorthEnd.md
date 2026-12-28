# Харовск · сход с асфальта у узла 207

Ветка `codex/ue56-north-end` от `1c15adf`. На Молодёжной у конца дороги 229 торцевой диск MI63 нависал над MI78, а внутри полоса и диск накладывались друг на друга на площади около 28,23 м². Теперь полотно заканчивается одним скатом. В PosadkaBake после Porches и перед построением коллизий и фонарей меняется только секция асфальта city_95. Существующие перроны и детали пары сохраняются. План, узлы, трафик и навигация прежние. Источник — геометрия проекта, © [участники OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0. Форма реальной обочины и её отметки в Харовске требуют обмера.

![Совпадающие камеры на торце и с двух сторон](Kharovsk/NorthEnd/End.jpg)

[Положение камер и входные меши](Kharovsk/NorthEnd/Pairs.json). Blender Cycles 4.3.2, P35M, 720×405, 32 отсчёта, боковой свет, сухие материалы приближены. В кадре два участка грунта, city_95 и city_228. Тень под асфальтом исчезла. Контур сохраняет углы исходного покрытия. Для проверки в игре важны зерно, загрязнение кромки и её вид на дальнем плане.

## Контакт с колесом

![Высоты на двух сечениях исходного и нового P35M](Kharovsk/NorthEnd/NorthEnd.png)

- [Геометрия](Kharovsk/NorthEnd/EndGeometry.csv). В секции 1 861 → 1 864 вершины и 1 728 → 1 742 треугольника. Материалы, лампы и число секций прежние. У изменённого фрагмента 36 граней, во всех 630 парах нет внутреннего перекрытия. Контур совпал на 425 104 точках с шагом 20 мм. На 14 рёбрах высота относительно земли была от +54,877 до +55,001 мм, стала от −1,587 до +0,000704 мм. Максимальный уклон 7,27 → 7,38 процента.
- [Результаты](Kharovsk/NorthEnd/EndWheels.csv), [поперечное сечение](Kharovsk/NorthEnd/EndCross.csv), [след колеса](Kharovsk/NorthEnd/EndWheel.csv). 601 положение через 2 см, три смещения, семь схем из world.json, четыре колеса по три точки на ширине 20 см. На каждую версию 151 452 вертикальных луча. Перепад более 3 мм за шаг встречался 252 раза, теперь 0. Максимум 55,397 → 1,061 мм. Это геометрические высоты без подвески и Chaos.
- GCC, Clang и GCC с ASan и UBSan выдали одинаковый P35M, повторный вызов идентичен. Отклонены восемь неверных входов. Повторно прошла проверка 4 445 сечений NorthContinuation с исправленным торцом.

## Повторение

Из unreal после RestoreData. Нужны C++20, Python, NumPy, Pillow и DejaVu Sans. Для съёмки подготовить также [северные плитки](NorthCanopy.md) и [лесной грунт](ForestFloor.md). Команды Blender приведены в Tests/NorthEndPreview.py.

```sh
d=Saved/VergeCheck
mkdir -p "$d"
g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -ISource/PosadkaBake/Private Tests/NorthEnd.cpp -o "$d/NorthEnd"
"$d/NorthEnd" Content/PosadkaData/meshes "$d"
python3 -B Tests/NorthEndSurface.py "$d"
python3 -B Tests/NorthEndBoard.py "$d"
cp Saved/North/Porches/After/detail_95.p35 "$d/After/"
python3 -B Tests/NorthContinuation.py Saved/North/NorthPlants "$d/After" Saved/North/After "$d/Continuation" --after Saved/North/Canopy/After.txt --paths Saved/North/Lanes/Paths.csv
```

На Windows выполнить `.\unreal\RestoreData.ps1` и `.\unreal\Prepare.ps1 -Engine $env:UE_ROOT -Smoke -Car vaz2114`. Проверить контакт колёс и кузова при съезде в обе стороны у X −1428,3 м, Y −1107 м, поперечный проезд, дождь, смену LOD и тени. Сравнить Nanite и фактическую коллизию с P35M. Проверить [Shots](../../Shots.md) на RX 6600. UE и Win64 здесь не запускались.
