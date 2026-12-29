# Кубена у Набережной

В сборке UE 5.6 только kubena_73 получает MI_Kubena. Подводный рельеф MI78 задаёт оптическую глубину у кромки. Материал рассчитывает нормаль волн двух масштабов и дождя. Три движения повторяются через 256 секунд. Геометрия берега и воды сохранена. Две дополнительные карты и четыре выборки на пиксель, при сжатии BC7 с MIP около 4 МиБ. Импорт и фактический формат в UE пока не проверены.

![Общие виды, Blender](Kharovsk/KubenaRipple/KubenaRipple.jpg)
![Берег и дождь, Blender](Kharovsk/KubenaRipple/KubenaOptics.jpg)

Код отклика шейдера проверен отдельно от движка. DXC ps_6_0 и ps_6_6, 5108 и 5420 байт. В Vulkan SwiftShader 61 440 результатов, максимальная абсолютная ошибка 6,246 × 10⁻⁸. Фильтрация исходных карт выполнена в Python. [Числа](Kharovsk/KubenaRipple/RiverShader.csv) и [области на кадрах](Kharovsk/KubenaRipple/RippleOptics.csv). На Windows после Prepare.ps1 проверить компиляцию M_Kubena, переход кромки при движении, отражения, MIP и туман, режимы дождя, стоимость Translucency в GPU Visualizer с фиксированной камерой на Набережной.

```sh
python3 -B Tests/KubenaMaps.py --check --out Content/Python/Kubena
python3 -B Tests/KubenaMaterial.py
python3 -B Tests/MaterialInventory.py
python3 -B Tests/KubenaShader.py Content/Python/make_materials.py Saved/Comparison/dxc/bin/dxc --dispatch Saved/Ripple
```

## Материал Кубены на игровой сетке

Диагностика Blender 4.3.2 Cycles по P35M, сухое освещение, 896 × 504, 40 выборок, зерно 205. Работает на тех же 274 треугольниках, что и проверка регистрации Кубены. Авторские карты уклона и глубины, последний слой построен по фактическому рельефу игры. © участники [OpenStreetMap](https://www.openstreetmap.org/copyright), ODbL 1.0.

Пары High и Bank используют готовые кадры After из проверки загрузки. Сверяем хеши входных мешей, количество треугольников, траву, текстуру деревьев, освещение и положение камеры. Повторяем ту же сцену, меняется материал воды. В паре Shore центр камеры X = −1577,3 м, Y = 226 м, высота 1,2 м над MI78. Откос в этой точке Z = −1,57793741 м. Ближайший берег находится в 1,414 м. Macro использует тот же центр камеры с объективом 38 мм и наклоном −35°. Для обеих новых камер сохранены исходный набор растений и LOD из Bank. Пара Rain сравнивает один Bank при rain=0 и rain=1 на воде с неизменным окружением. Атмосфера, освещение и геометрия в каждой паре одинаковы. Капли в воздухе и мокрая улица в этом опыте не моделируются.

* Две линейные карты с билинейной фильтрацией, повтор KubenaFlow, ограничение по краям KubenaDepth. Время 0 с. Поворот второй выборки, инверсия V и соответствующая смена знака Y касательной нормали проверяются на всех треугольниках. Максимальная ошибка перевода UV0 в метры 0,045 мм на выгруженной сетке.
* Для Cycles использованы Principled BSDF, Alpha и IOR 1,333. Коэффициент Френеля при нормальном падении около 0,02037, в UE параметр Specular 0,255 даёт около 0,0204. Способ смешивания прозрачных слоёв и отражения отличаются от движка. На частоте обновления и качестве отражений UE результаты Blender не основаны.
* В RippleOptics.csv каждая область задаётся пикселями [x0,x1) × [y0,y1) при исходном разрешении. Экранная яркость рассчитана по кодам RGB после AgX с весами 0,2126 / 0,7152 / 0,0722 по шкале 0–255. White и black считают полное насыщение всех трёх каналов от 254 или до 1 соответственно. Физическая яркость, компрессия карт, MIP, мерцание в движении и нагрузка видеокарты остаются для проверки в UE 5.6.

Запуск из `unreal/` после двух ракурсов загрузки Кубены и генерации карт. Пути в View.json и Blender.json должны указывать на неизменённые исходные сцены, запуск ведётся из той же рабочей папки.

```sh
d=Saved/RootWater
r=Saved/RootWater/Ripple
python3 -B Tests/KubenaRippleBasis.py "$d/kubena_73.p35"
for shot in Bank High Shore Rain Macro; do
    extra=
    view=$shot
    if [ "$shot" = Shore ]; then extra=--shore; view=Bank; fi
    if [ "$shot" = Rain ]; then extra=--rain; view=Bank; fi
    if [ "$shot" = Macro ]; then extra=--macro; view=Bank; fi
    blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/ForestBlender.py -- "$d/$view" --ripple "$r" --ripple-textures Content/Python/Kubena --width 896 --samples 40 $extra
done
python3 -B Tests/KubenaRippleBoard.py "$r" --detail
```
