# Харовск • БПАН 35

**Все кадры — Blender 4.3.0, Cycles CPU. В Unreal Engine 5.6 на Windows результат пока не подтверждён.** Для просмотра использованы реальные секции P35M после DressBay, «Сарай» из экспорта проекта, координаты Rect Light из PosadkaBayLight.h и карты Workshop. Превью приближённо воспроизводит материал, экспозицию, тени и отражения. Сборки Windows в этом каталоге нет.

[Сравнение двух камер](Comparison.jpg) · [Краска и открытый капот](Paint.jpg) · [Четыре крупных плана](Details.jpg)

## Две камеры до и после

Первая пара снята с точки (680, 508, 209) см при горизонтальном угле 88°, вторая с (−563, −534, 223) см при 92°. Внутри каждой пары сохранены положение, ориентация, фокусное расстояние, краска и AgX Medium High Contrast.

| 1cd75c0 | Версия с вывесками и новым светом |
| --- | --- |
| [![Ворота и карта](../PBR/Overall.jpg)](../PBR/Overall.jpg) | [![Общий план со стороны ворот](Overall.jpg)](Overall.jpg) |
| [![Красная машина и северная стена](../PBR/Reverse.jpg)](../PBR/Reverse.jpg) | [![Обратный ракурс](Reverse.jpg)](Reverse.jpg) |
| [![Старый верстак](../PBR/Bench.jpg)](../PBR/Bench.jpg) | [![Рабочая лампа, инструмент и масло](Bench.jpg)](Bench.jpg) |
| [![Карта и щит](../PBR/Map.jpg)](../PBR/Map.jpg) | [![Фурнитура и электрощит](Map.jpg)](Map.jpg) |

## Кузов и облёт

| Чёрная эмаль | Красная эмаль |
| --- | --- |
| [![Чёрная](Black.jpg)](Black.jpg) | [![Красная](Red.jpg)](Red.jpg) |
| [![Открытый капот](Hood.jpg)](Hood.jpg) | [![Моторный отсек](Engine.jpg)](Engine.jpg) |

[Белая, № 13](White.jpg) · [Чёрная, № 14](Orbit14.jpg) · [Красная, № 1](Orbit1.jpg). Для каждого цвета снято 12 положений игровой камеры с шагом 30°. На стекле и капоте под некоторыми углами видны яркие узкие блики. По неподвижным кадрам нельзя оценить временное мерцание.

## Оборудование

| Южная и западная стены | Восточная и северная стены |
| --- | --- |
| [![Световые трубки и вытяжка](Sign.jpg)](Sign.jpg) | [![Шиномонтаж](Tyres.jpg)](Tyres.jpg) |
| [![Радиоприёмник и упаковка](Radio.jpg)](Radio.jpg) | [![Запасы масла](Stock.jpg)](Stock.jpg) |
| [![Замок и выключатель](Door.jpg)](Door.jpg) | [![Тканый ковёр](Rug.jpg)](Rug.jpg) |
| [![Стена и решётка лампы](Brick.jpg)](Brick.jpg) | [![Атлас надписей](../../../Content/Python/Workshop/g_labels.png)](../../../Content/Python/Workshop/g_labels.png) |

Кирпич и дверь сняты при проверке геометрии до установки новых светильников. Крупный план букв снят до замены запасных колёс за камерой. Остальные новые планы и серии облёта используют итоговую сетку. Кириллица на упаковке, силуэт универсала и буквы БПАН построены для этой мастерской. Для атласа использована гарнитура DejaVu Sans. [Источники сканов CC0](../../../Content/Python/Workshop/SCANS.md). Подоснова плана города — © участники OpenStreetMap, ODbL. Видеоматериалы с YouTube в игру не переносились.

## Что изменилось в UE

- PosadkaBakeCommandlet вызывает DressBay перед сборкой SM_garage. За геометрию отвечают P35BayDetails.h и включаемые им файлы P35Bay*.inl. При несовпадении групп исходной сетки сборка прерывается, чтобы не вырезать соседние треугольники.
- Общий генератор make_materials.py задаёт параметры графа Garage. В MI_Garage_33 плакаты используют прежнюю область UV0, а упаковка и таблички используют U от 1 до 2. В MI_Garage_29 яркость трубок задаёт V. Карты цвета импортируются в sRGB, рельеф и шероховатость остаются линейными. Изношенные уголки нанесены в материале пола.
- Светильники создаёт APosadkaMode::Workshop вместе с помещением. Контровой свет с красным оттенком даёт тень. Цветная подсветка рам ограничена по радиусу. Камера, транспорт и общие параметры рендера в этом проходе не менялись.

| Затраты | 1cd75c0 | Текущая версия |
| --- | ---: | ---: |
| Вершины до построения Nanite | 299 987 | 540 029 |
| Треугольники | 199 674 | 550 027 |
| Размер P35M в байтах | 13 195 752 | 26 041 500 |
| Секции / MI_Garage | 10 / 10 | 10 / 10 |
| PNG в Workshop | 14 | 15 |
| Rect Light / с тенями | 14 / 12 | 20 / 13 |
| Суммарный поток в люменах | 34 765 | 45 790 |

Для g_labels в BC7 с полной цепочкой mip-уровней нужно около 1,33 МиБ. Сетка выросла на 350 353 треугольника. Существенны также полная резервная сетка и стоимость дополнительной тени. Замеры времени GPU, памяти Nanite и реального числа аппаратных сэмплеров требуют редактора.

## Воспроизведение

Из корня в Bash после восстановления Content/PosadkaData по [инструкции проекта](../../../README.md). Для DXC укажите путь к установленному компилятору.

```bash
set -e
D=unreal/Content/PosadkaData
R=unreal/Saved/BayReview
T=unreal/Tests/Garage
mkdir -p "$R"
python3 tools/unreal/source_data.py
python3 tools/test/test_make_materials.py
python3 "$T/import_contract.py"
python3 "$T/check.py" --source "$D" --dxc dxc
for name in BayDetails Orbit Garage/Shelf Garage/Door Garage/OrbitLight Coachwork; do
    c++ -std=c++20 -O2 "unreal/Tests/$name.cpp" -o "$R/${name##*/}"
done
"$R/BayDetails" "$D/meshes/garage.p35" "$R/garage.p35"
"$R/Door"
"$R/Shelf" "$D/meshes/garage.p35"
"$R/Orbit"
"$R/OrbitLight" > "$R/orbit.txt"
"$R/Coachwork" "$D" "$R/panels" saray
```

Проверены 1411 файлов в 12 архивах, 39 тестов импорта и отдельный тест графа. DXC проверил изолированный узел WORKSHOP с профилем ps_6_6. Сборки BayDetails с -O2 и с -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie дали одинаковый экспорт SHA-256 `be5bd92bdab120ac96285764868b7e7774b908aee26468f6d365ea29d1120b71`. В Shelf проверены девять колёс и 43 ёмкости, максимальная ошибка радиуса контрольной банки составила 0,19 мм. В Door глубина ручки от облицовки составила 19,18 см. Orbit прошёл 6000 переходов при 30, 60 и 120 Гц.

Для получения кадров с теми же точками камеры нужны Python 3.11, bpy 4.3.0 и NumPy 1.26.4. Команды выполняются в той же оболочке. Для пары «до» повторите экспорт и просмотр в отдельной копии 1cd75c0 с файлами atlas.txt и red.txt.

```bash
render_bay_review() {
    python3 "$T/surfaces.py" --garage "$R/garage.p35" --panels "$R/panels" --source "$D" --threads 4 "$@"
}
for view in club workshop atlas; do
    render_bay_review --trace "$T/$view.txt" --out "$R/$view" --paint 14 --width 1088 --samples 10
done
cat "$T/red.txt" > "$R/red.txt"
tail -2 "$T/club.txt" >> "$R/red.txt"
render_bay_review --trace "$R/red.txt" --out "$R/red" --paint 1 --width 1008 --samples 8
render_bay_review --trace "$T/hood.txt" --out "$R/hood" --paint 1 --width 1008 --samples 8 --bonnet
for paint in 13 14 1; do
    render_bay_review --trace "$R/orbit.txt" --out "$R/color$paint" --paint "$paint" --width 416 --samples 4
done
```

## Проверка на Windows x64

1. Подготовить UE 5.6, Visual Studio 2022 с инструментами C++, Windows SDK, DX12 и SM6. Взять отдельные копии 1cd75c0 и текущей ветки гаража. В каждой из каталога unreal с закрытым редактором выполнить команды PowerShell.

```powershell
$env:UE_ROOT = 'C:\Program Files\Epic Games\UE_5.6'
.\Prepare.ps1 -Smoke -Sever35
```

2. Проверить логи импорта, сборку Nanite и компиляцию M_Garage. У SM_garage должно быть десять слотов. Проверить g_labels с sRGB, линейные `*_nr`, читаемость карты, шильдиков и упаковки, толщину трубок на удалении.
3. В демонстрации «Север 35» открыть примерку клавишей C и затем Tab. По очереди проверить белый, чёрный и красный, выполнить оборот мышью и приблизить камеру колесом. Проверить тени под четырьмя колёсами, отражения вывески на капоте, переходы Lumen, VSM и TSR в движении. Отменить примерку Backspace. Открыть двигатель клавишей M или отдельно запустить `.\Prepare.ps1 -MotorTour`.
4. Дважды выйти и вернуться клавишей G. Убедиться, что свет выгружается вместе с помещением. Сравнить на одинаковой камере после прогрева `stat unit`, `stat gpu`, `stat RHI`, `stat streaming` и `ProfileGPU`.
