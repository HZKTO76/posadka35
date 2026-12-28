# Проверка совместимости с UE 5.6

## Входы вокзала B3

`Source/PosadkaBake/Private/P35StationDoors.h:86–285`, `P35KharovskStation.h:231–251`. [Сравнение](Docs/Handoff/StationDoors.md) использует наружные габариты из модели, оценивает внутренние элементы по фото 2013 года. По всему кадру D1 совпадает хуже. Проверить привязку по второму виду, дальние mip MI84, контакт с ручками и тени в UE 5.6. Показатели производительности на RX 6600 не измерены.

## Харовская · переплёты

P35KharovskStation.h:238–243 и P35StationTransoms.h:58–83. [Измерения по фото](Docs/Handoff/StationTransoms.md). Положение нижних перекладин относительно фасада остаётся выше меток 2013 года. В UE нужны проверка затенения, столкновений и стоимости ближнего слоя при проезде. В B3 нет достаточной современной полевой привязки.

## Харовская · решётки вокзала

P35KharovskStation.h:242–246 и P35StationGrilles.h:91–104. Окна и крепления по P35M, дата фото 2013. Риски — исчезновение решёток на границе дальности detail, тени и актуальность здания. Проверить [с перрона](Docs/Handoff/StationGrilles.md) в UE. Для шин в PosadkaTornWheel.cpp:232 и make_materials.py:440 проверить CPD26 и перегибы при смене давления.

## Шина на уклоне · codex/ue56-heel-grade

[Протокол и камеры](Docs/Handoff/HeelGrade.md). P35M, TyreOnset, DXC и SwiftShader проверены вне UE. Остаются редкие перегибы float32, слабая опора других профилей и проверка поз шасси в игре. Повторно запечь материал, проверить переключение слотов после ремонта, замерить время GPU на RX 6600.

## Платформа Харовской

[Сводка и источники](Docs/Handoff/KharovskStation.md). PosadkaBakeCommandlet.cpp, 436–460, и P35KharovskStation.h, 33–254, требуют совместного запекания city_39 и detail_39. Проверить коллизию края платформы, уклон тыльной части до 14,2 %, подход с площади и дальний слой. PosadkaMode.cpp, 421, добавляет сдвиг семи ночных ламп. Проверить с новым запеканием при смене времени суток и переходах между плитками. Положение настила и отметки на местности не подтверждены.

## Замин при уже порванной боковине

[Контроль на плоскости](Docs/Handoff/DentedHeel.md) разделяет влияние обода и ход шасси. Испытать в UE совместные импульсы на поребрике, повторное касание и ремонт.

## Рельеф у разрыва

[Измерения по треугольникам](Docs/Handoff/StampFlex.md) охватывают 190 поз и одно направление надреза. Проверить блики на скрытых кромках и на других глубинах разрыва. При замине обода отдельно подтвердить опору боковины.

## Маркировка при неполном разрыве

[Сводка и проверки](Docs/Handoff/PartialContact.md) описывают фазу 0 на двух профилях. Изменение нормали на 90° не измеряет самопересечение. Проверить участки на шагах 10, 17, 192 и 238, затем другие фазы и рельеф в игре. До замеров в UE результаты относятся к стенду.

## Кромка трёх улиц Харовска

[Шесть станций](Docs/Handoff/Porches.md) проверены на P35M. Перезапечь обе части четырёх плиток, проверить CheckWorld, вид со стороны дороги, фактические входы и адресную табличку по фотографиям. У B1364 и B2567 изменений нет. Независимое подтверждение масштаба по районам ещё требуется.

## Опора пятки шины

[Стенд и шаги](Docs/Handoff/TyreOnset.md) проверяют штатную шину ВАЗ-2114 и MT на «Ниве». На автомобиле в UE нужны измерения ранних лучей и сборки после повторного удара, съёмка рельефа и уклонов. Целевые кадры и производительность RX 6600 пока не подтверждены.

## Повторное раскрытие прорези

[Проверка](Docs/Handoff/Reopen.md) охватывает механическую модель и пересчёт места в координатах ступицы на стенде. Остаются реальные контакты с препятствием при крене и клевке, проход Smoke с повторной сборкой, кадр и цена пересборки на RX 6600. Одна шина пока поддерживает одну локальную прорезь.

## Молодёжная и север Харовска

[Проверка выгрузки](Docs/Handoff/KharovskExtent.md). Нужны подтверждение места окончания асфальта, проверка [освобождённого проезда](Docs/Handoff/Molodezhnaya.md) в UE, исправление кромки и выступающих грядок и датированные независимые опоры для северной полосы. Контур place=town имеет справочное значение.

## Шина «Экспедиция» под нагрузкой

[Методика](Docs/Handoff/TrailContact.md). На позднем этапе разрыва прижатие подключено. На плоской опоре глубина до 3,93 мм. На уклонах при половинном весе поправки остаётся 12,12 мм. Проверить раннюю стадию, смену уже повреждённой шины, удар о поребрик, компонент и параметр 25 в Smoke, сборку Win64 и пики одновременного разрыва четырёх шин.

## Окантовка короткой боковины R14

[Плотная проверка](Docs/Handoff/ShortWall.md) оставила 65 событий слева и два справа. На шаге 1664 в соседнем сечении маркировка ещё утоплена на 1,07 мм. Нужны проверка на реальном GPU с косым освещением, повторный удар и ремонт в UE.

## Прижатая боковина и рельеф

[Контакт с дорогой](Docs/Handoff/TyrePlane.md). Для ранней стадии остаётся до 14,01 мм проникновения под плоскость, в поздней серии R14 осталось 424 поворота нормалей. В промежуточных положениях R14 при плотном шаге есть и новые перегибы от прижатия. На экспедиционных шинах поправка отключена. Проверить обновление M_StockTyre, уклон, ремонт, смену колёс и время всего кадра в UE 5.6.

## Стоимость разрыва шин

[Автономные замеры](Docs/Handoff/CutBudget.md) не включают создание и загрузку компонентов. 10 из 768 замеров GCC и 8 из 768 Clang заняли больше 16,67 мс CPU. В UE проверить также память, перестроение LOD0 и повторный удар. Заявлять 60 к/с по этому тесту нельзя.

## Опора при отделении пояса

[Испытания и ограничения](Docs/Handoff/TreadContact.md). Плоскость на стенде не воспроизводит дорожный меш и движение кузова при столкновении. На ВАЗ-2114 при развале 0,10 рад видимое погружение резины увеличилось на 1,15 мм. Проверить профиль плеча, поперечный уклон и ремонт на реальной дороге. Нужны UE 5.6 и замер нескольких разрывов за кадр.

## Масштаб Харовска

[Проверки и ограничения](Docs/Handoff/KharovskScale.md). Нет независимых контрольных обмеров, подтверждения границ города, рельефа и высот домов. Пробная привязка вычислена отдельно. После неё 19 из 285 длин отклоняются сильнее. Изменения уровня, фасады, коллизии и визуальное соответствие 1:1 ещё не подтверждены.

## Канавки и разрыв через рельеф

[Замеры и воспроизведение](Docs/Handoff/TyreCreases.md). После перепекания проверить в UE точность дна канавки на правой передней шине ВАЗ-2114 при сильном сжатии, включая 101°. Замерить задержки при одновременном разрыве нескольких шин. Требуются MSVC и запуск Win64.

## Погнутая закраина в движении

[Кадры, тесты и ограничения](Docs/Handoff/DentContact.md). В UE 5.6 проверить соответствие фазы замятия на GPU и в физике, опору при повторном ударе, четыре перекрывающихся замина, возврат колеса после отрыва и штатный обод «Сарая».

## Маркировка и волокна корда

[Порядок проверки и контрольные кадры](Docs/Handoff/TyreStamp.md). Перепечь колёса, повторить разрыв в MSVC и проверить в UE сжатие букв и нитей при вращении. В полном обороте остаются два локальных перегиба вне штрихов.

## Опора открытого диска

[Кадры, геометрия и ограничения](Docs/Handoff/RimPlane.md). После `12e7b2c` проверить компиляцию в UE 5.6, последствия изменения дорожной плоскости, работу DrawRimStroke с повреждённым ободом и затраты при четырёх обнажённых дисках. Время на RX 6600 ещё не измерено.

## Отделение пояса

[Измерения и сценарий](Docs/Handoff/BeltRelease.md) для кода до `39cdb32`. Проверить в UE 5.6 Win64 контакт обеих закраин, положение протектора и искры при потере пояса на сухой и мокрой дороге. Остаётся изменение высоты ступицы на 2,21–4,28 мм.

## Осадка после разрыва

[Автономные прогоны, Blender и порядок проверки](Docs/Handoff/Casing.md) для изменений до `86c45c6`. Нужны компиляция UE 5.6, проверка порядка Tick, удара на дороге и посадки колеса на стенде, осмотр штампа у опоры и замеры RX 6600.

## Плечо покрышки

[Данные запекания и осмотр](Docs/Handoff/Shoulder.md) для кода до `6cfb51f`. Требуются полное запекание в UE 5.6, осмотр кромки при качении, проверка надписей и замеры на RX 6600.

## Опора по колёсам

[Сценарии и ограничения](Docs/Handoff/WheelSupport.md), код до `cd9e711`. Автономные проверки пройдены. В UE 5.6 проверить вывешивание и повторное касание после шипов и разрыва, сверить ContactPatch с нагрузкой, проверить звук, тени и коллизии.

## Пятно контакта шины

[Сравнения и сценарии](Docs/Handoff/Footprint.md) для кода до `7f05f15`. Проверены C++, CPU-копия смещений и DXC. Снимки из Blender. В UE 5.6 проверить повторное запекание, тени, борт, вид сбоку, вращение и стоимость на RX 6600.

## Боковой зацеп колеса

[Проверки, стоимость и контрольная точка под Windows](Docs/Handoff/SideKerb.md) для кода до `ed114e6`. C++ проверен автономно. Кадры из Blender.

- `Source/Posadka35/PosadkaCar.cpp:503–630,685–687`, `PosadkaSideKerb.h`, `PosadkaWheelhouse.h`. Проверить в UBT и Chaos лучи у фаски, путь после контакта и столкновение кузова при занижении. На 30, 60, 120 кадрах/с проверить единичность удара, отъезд, новое касание и ремонт. Профилировать до 480 дополнительных трассировок в секунду на ходу по пустой дороге.
- `PosadkaKerbProfile.h`. Проверить у земли складку спущенной шины, видимый зазор до хода стойки, место схода борта и форму смятого обода, в том числе со сменными дисками. Нужна калибровка по реальным испытаниям.

## Удар по локальному участку корда

[Сравнение, контрольные параметры и проверка Win64](Docs/Handoff/LocalCord.md) по коду `ceac909`. Результаты C++ и Blender готовы к проверке в UE 5.6.

- `Source/Posadka35/PosadkaDamage.cpp:252,312`, `PosadkaCar.cpp:97–101`. Проверить положение контакта на повёрнутом колесе при смятии панели, сохранение карты по машине в текущем сеансе и её очистку при ремонте. Формат сохранений не менялся.
- `PosadkaTyreFailure.h:37–86`, `PosadkaCordImpact.h:14–78`, `PosadkaWheelhouse.h:94–112,208–245,377`. Проверить в UBT, затем на 30/60/120 кадрах/с на сухом и мокром покрытии. Нужны фактические замеры предела пробоя и ресурса, визуальная проверка контакта с аркой, подъёма боковины и переворота грани протектора в пятне контакта. Профилировать память и время шага при нескольких повреждённых шинах.

## Ход шины и соединения ступицы

[Стенды и инструкция Win64](Docs/Handoff/WheelTravel.md), реализация по `8a2b2a0`. Готово к проверке.

- `Source/Posadka35/PosadkaWheelLinks.cpp:20–115`, `PosadkaCar.h:150–154`. Проверить UBT/UHT, время жизни кеша, смену секции, свойства MI_1 и тени на стоянке и после обновления. В редакторе проверить отложенное уничтожение сменных компонентов. В отладочном стенде интерфейсы UE заменялись заглушками.
- `PosadkaHalfshaft.h:61–79,254–277`, `PosadkaMode.cpp:865,1118`. Проверить обе позы тормоза с масштабами Matiz и Tico и истинные смещения после повреждения. Зазор у торца шарнира около 0,02 мм. Проверить наложения, скрытие на нештатном суппорте и видимость сразу после возврата к штатному.
- `Source/PosadkaBake/Private/P35Matiz.h:697–717`, `P35Tico.h:784–796`, `P35MatizMotor.h:286–323`, `P35WheelLiner.h`. Повторить PosadkaBake. Осмотреть швы и переходы LOD, подушки и скобы, крышу арки при пробое, соседние панели багажника и стык старого патрубка с поперечиной Tico. Профиль оборота не включает смятие резины на GPU.

## Тормоза и замятый обод

[Парные кадры, ограничения и команды](Docs/Handoff/BrakeFit.md), реализация по `288fb8e`. Готово к проверке в UE 5.6 Win64.

- `Source/PosadkaBake/Private/PosadkaBakeCommandlet.cpp:198–199,243–246,261–281,320–326,621–627`. Проверить UBT, оба SourceModel, ручной порог ScreenSize, неизменность секций, вида и количества треугольников после повторного запекания и cook. Переход LOD проверить в движении и на трафике в Shots, замерить RX 6600. Вблизи один тормоз вырос с 1 706 до 15 398 треугольников.
- `Source/PosadkaBake/Private/P35WheelCarrier.h:39–66` и `Content/Python/make_materials.py:237–308`. Сверить посадку тыльной опоры и смещения WPO при нескольких заминах, на голом ободе и при ремонте. Минимум 0,05 мм относится к плоскости крепления в исходной модели. Возможны блики на близких поверхностях в игре.
- `Source/PosadkaBake/Private/P35Lineup.h:246–249` и `P35MatizMotor.h:154–166,287–292,358–362`. Проверить зазоры щитка, настила багажника и магистралей на крайних ходах с тюнингом и повреждением стойки. Сохранились контакты резины с соседними поверхностями у 2108 и 21106. У Matiz и Tico остаётся соединить неподвижный привод и трубки с подвижными деталями.

## Потеря покрышки, фрагменты и контакт обода

[Проверки и воспроизведение](Docs/Handoff/Bare.md), код по `3ccb1a4`. Стенды подтверждают расчёт, экспорт P35M и отдельный звук. В UE 5.6 Win64 проверить первое переключение секций, материал фрагментов, трассировку статической сцены и флаг DirtRoad, посадку после переворота, ремонт, переход в пеший режим, запуск без редактора и стоимость на RX 6600. Требуют исправления пересечения ободов с тормозами в [495 пробах](Docs/Handoff/Bare/BrakeHits.csv). Порог разрушения шины и состав обрывков не калиброваны по натурным экспериментам.

## Разрыв боковины и опора

[Результаты и шаги Windows](Docs/Handoff/Cord.md), код по `057fd4a`.

- `Source/PosadkaBake/Private/PosadkaBakeCommandlet.cpp:256–265` и `Source/Posadka35/PosadkaTornWheel.cpp:18–247`. Проверить UBT, доступ к буферам LOD0 в приготовленной сборке, материалы, точность UV и цвета, видимость исходника, передачу данных обода, повторную примерку, восстановление и память компонентов. Тесты на реальных компонентах добавлены к `PosadkaMode.cpp:944,969,2158`, здесь не запускались.
- `Content/Python/make_materials.py:325–353`, `PosadkaTyreSeat.h:38–44`. Проверить центральную опору, боковой уклон, развал, 228 остаточных поворотов нормалей на плечах под нагрузкой и контакт с протектором изнутри. Модель игрового времени на CPU и автономная компиляция HLSL не измеряют паузу загрузки меша в UE.

## Косой наезд на бордюр

[Сценарий и ограничения](Docs/Handoff/Kerb.md), исходники по `6269eb8`.

- `Source/Posadka35/PosadkaCar.cpp:494–565`, `PosadkaWheelhouse.h:110–210,257–274`, `PosadkaRimImpact.h:112–130`. Проверить горизонтальный запрос в Chaos при коротких дистанциях, обработку односторонней коллизии, смену фазы, узкую ступень между лучами и отрыв колеса. Если обе площадки найдены, но стенки нет, остаётся приближение поперечного порога.
- Порог прочности и пробег на перегрузе требуют физической калибровки. Проверки датчика на city_19 не учитывают столкновение кузова до наезда колеса. Нужны полный проезд и замеры Win64.

## Вентиль, крепёж и колпаки

[Профили и методика проверки](Docs/Handoff/Valve.md), код по `382cf15`.

- `Source/PosadkaBake/Private/P35RimFittings.h:107–198`, `PosadkaBakeCommandlet.cpp:117–125,235`. Полностью пересобрать раздельные диски, проверить коды цвета вершин после запекания, сохранение покраски и положение «Сетки» на всех размерах.
- `Content/Python/make_materials.py:248–316,2337`. Проверить CPD, зазоры под колпаком, отражения, границы WPO, переходы LOD и расход GPU в UE. Проверка на CPU закрывает исходный выступ крепежа в двух снятых случаях. Остаются касания тарелки литья и исходный зазор колпачка Нивы.

## Перегрузка корда и повторное смятие обода

[Физические проверки, кадры и шаги для Windows](Docs/Handoff/Folds.md). Номера строк по `e131580`.

- `Source/Posadka35/PosadkaTyreFailure.h:49–67`, `PosadkaWheelhouse.h:244–262`. Проверить перегрев и ресурс на реальных шинах перед калибровкой. В игре нет расчёта температуры и каталожного индекса нагрузки. Нужен контроль одновременных перегруза, защемления и схода борта, скольжения, прыжков и движения назад.
- `PosadkaRimImpact.h:69–185`, `PosadkaCar.cpp:183–204`, `Content/Python/make_materials.py:212–263,2250–2276`. Подтвердить поворот, обнуление CPD 8–19 и освещение деформированного металла. Пятый удалённый загиб не записывается. Проверить реальный проезд узких кромок между шагами.
- `Source/PosadkaBake/Private/P35MatizRim.h:194–196`, `P35NivaRim.h:89–90`, `P35RimBarrel.h:12–84`, `PosadkaBakeCommandlet.cpp:229`. При прямом ударе в основание вентиля или крепёж сменного диска неподвижная фурнитура может выступить над загнутым металлом. Проверить особенно `mod_rims_5`, тормоза при смене комплекта, субмиллиметровые просветы после схода и края пятна контакта. Геометрического разреза резины и отрыва нитей корда нет.

## Удар обода о кромку

[Стенды и проверка на Windows](Docs/Handoff/Rim.md). Строки по `c616879`.

- `Source/Posadka35/PosadkaCar.cpp:517–544`, `PosadkaWheelhouse.h:114–137,181–204`, `PosadkaRimImpact.h:42–102`. Луч под центром колеса может пропустить узкую кромку между шагами или поздно заметить её под ступицей. Нужен проезд по реальной коллизии города в обе стороны. Высота препятствия и усилия пластического изгиба требуют калибровки.
- `Source/Posadka35/PosadkaCar.cpp:197–201`, `PosadkaMode.cpp:1110`, `PosadkaDamage.cpp:310`, `Content/Python/make_materials.py:211–222,1992,2225–2255,2660–2680,2915`. Проверить CPD 8–10, переключение размеров и дизайнов, восстановление после примерки и ремонта. Важны отражения и тени у замина, клейма и вентиль шины. Выборки P35M для сменных дисков сделаны до последней обработки импортером C++.
- `Source/Posadka35/PosadkaCar.cpp:575–577`, `PosadkaTyreSound.h:112–133`. Сопоставить наезд и момент звука в реальной очереди двигателя. Вне UE проверены только синтез, смешивание и сброс событий.

## Сход борта шины и звук

[Стенд и команды для Windows](Docs/Handoff/Bead.md). Номера строк относятся к `991f398`. Нужна полная пересборка в UE 5.6 и проверка производительности на RX 6600.

- `Source/Posadka35/PosadkaCar.cpp:192–195`, `Content/Python/make_materials.py:214–342,2204–2208`. На штатной и сменной шинах проверить передачу CPD 5–7 и поведение надписи при повороте нагруженного колеса. Риски — разрыв у букв, дрожание у опоры и неверная сторона схода. Материал смещает отдельный борт шины, сетка остаётся общей.
- `Source/Posadka35/PosadkaCar.cpp:268,565,734`, `Source/Posadka35/PosadkaDamage.cpp:327`. Проверить задержку относительно изображения при заполнении очереди звука мотора, сильные одновременные удары, отсутствие повторного хлопка после входа в машину и тишину при ремонте.
- `Source/Posadka35/PosadkaTyreBead.h:58–93`, `Source/Posadka35/PosadkaTyreDamage.h:76–135`. Нужна дорожная проверка усилия срыва, потери бокового сцепления и порога опрокидывания. Нагрузки и прочность оценочные. Зацеп обода за край покрытия отдельно не учитывается.

## Шины и колёсные ниши

[Порядок испытаний и результаты автономных стендов](Docs/Handoff/Tyres.md). Перезапечь сетки и проверить в UE 5.6 выбор слотов штатного колеса, маркировку R14, просадку и Custom Primitive Data 0–4 при смене комплекта и ремонте. Нужны дорожные проверки порогов пробоя и защемления, сохранения колеи и положения букв. Для моторного отсека 21106 остаются пересечения. На RX 6600 ещё нет замеров. Текущая модель относится к машине игрока.

## Крыло и передняя дверь

[Воспроизведение и контрольные кадры](Docs/Handoff/Seam.md). Подтверждён автономный стенд. В UE 5.6 остаются следующие проверки.

- `Source/Posadka35/PosadkaPanels.h:1583–1616,1629–1667`. Проверить заднюю кромку крыла у молдинга до и после отрыва бампера, особенно Tico и короткую Ниву. Для обоих экипажей с профилем 6 проверить смещение низа стойки и прилегающих деталей при боковом сносе колеса, отрыве двери, открывании, смене машины и ремонте. На ДПС Спорт при скользящем ударе остаётся зацеп шины с крылом и основой.
- `Source/Posadka35/PosadkaBodyField.h:257,349`, `PosadkaSheet.h:173`. Повторить сравнение в MSVC с реальным FP16, проверить края поля и время потока Game при нескольких авариях. Ускорение на Linux не определяет частоту кадров Windows.

## Ступицы, арки и посадка спущенных колёс

[Парные кадры, нагрузки и ограничения](Docs/Handoff/Hub.md). Подтверждены автономные расчёты. Не проверено в UE 5.6 на Windows.

- `Source/Posadka35/PosadkaCar.cpp:192–194,383`, `PosadkaDamage.cpp:81,297`, `PosadkaBodyField.h:510`. Проверить согласованность начальной позы, смену машины, восстановление высоты после R, смещение трассировки и схождение на нескольких подшагах. Сверить CPU с реальной выдачей текстуры и затраты при нескольких машинах.
- `Source/Posadka35/PosadkaPanels.h:1117,1344,1370`. Проверить в игре шину, дверь и складки при наклоне кузова, повёрнутом руле, тюнинге, отрыве и спущенной шине. Упор арки приближён по штатному размеру. Риски — рост контакта крыла с дверью и новые короткие касания бампера на Tico и Ниве ДПС.
- `Source/Posadka35/PosadkaCivilCar.cpp:389–421`. На бордюре проверить повторную привязку свободных деталей, высоту пятна контакта и положение искр при изменении подъёма кузова.

[Крепления фар и решётки](Docs/Handoff/Clips.md). Убедиться в UE 5.6, что материал считывает параметры, смена машины и ремонт скрывают старые обломки, при отъезде частицы остаются на месте. Проверить стоимость нескольких аварий на RX 6600.

[Брус и номер](Docs/Handoff/Rails.md). Нужны повторное запекание панелей и комплектов на Win64, контроль колёс ДПС, ПТФ и решётки 2103 при 17,4 и 21,4 м/с.

## Натяжение облицовки, оптика и опора решётки

[Четыре пары кадров и измерения](Docs/Handoff/Strain.md). Автономные тесты не проверяют работу шейдеров и контакты Chaos в UE.

- `Source/Posadka35/PosadkaBodyField.h:212,506`. На Win64 проверить P99 времени перестроения, запись поля FP16, сильные складки на 21106 и ход узкой балки классики независимо от опор номера.
- `Source/Posadka35/PosadkaPanels.h:337,346,1236,1257,1396`. Сравнить на 1118 реальное положение фары и пучка, вылет торца бампера и ход крыла при ударе. У 2131 проверить касания на первом шаге срыва.
- `Source/Posadka35/PosadkaPanels.h:877`. Проверить спящую решётку у стены, сход с бордюра и пробуждение на уклоне. У 2110 убедиться, что решётка не зацепилась за облицовку.

## Выход из креплений и контакт с дорогой

[Сравнение семи ракурсов, тесты и ограничения](Docs/Handoff/Guides.md). Проверено на автономном стенде, требуется Win64.

- `Source/Posadka35/PosadkaPanels.h:335,385,489,636`. Проверить вынос оси капота и положение корпуса фары со штатной и сменной геометрией. Сверить направленность ближнего света и режимы после ремонта.
- `Source/Posadka35/PosadkaPanels.h:848,1158,1228,1367`. Проверить переход в покой на уклоне, снятие опор после отъезда, ход бампера Калины и угловой удар в Priora. Контакты на первом шаге отрыва остаются.
- `Source/Posadka35/PosadkaBodyField.h:211,243`. Сравнить с MSVC на Win64. Контролировать время перестроения, зазоры и блики после записи FP16. Результаты Linux не подтверждают частоту кадров на RX 6600.

## Передние бамперы, опора 2114 и капоты

[Измерения и воспроизведение](Docs/Handoff/Supports.md). Статус — автономные проверки прошли, запуск Win64 не подтверждён.

- `Source/Posadka35/PosadkaBodyField.h:210,404` и `Source/Posadka35/PosadkaPanels.h:984,1074,1228`. Проверить после загрузки FP16 в `PosadkaDamage.cpp:231` смещение вершин, нормали в складках, край поля, растяжение фактуры и время CPU при нескольких повреждённых машинах. При косом ударе 25 м/с появились пять новых сочетаний пересекающихся деталей.
- `Source/Posadka35/PosadkaPanels.h:348,1315`. Проверить открывание капота Нивы и Matiz, переход на свободную траекторию, видимость щитка и дополнительный расчёт поля 2114 до разрыва креплений. Не проверено на сменной геометрии в игре.
- `Source/PosadkaBake/Private/P35Lanos.h:181,876,917`, `Source/PosadkaBake/Private/P35LanosApron.h:103`. После повторного импорта и упаковки проверить шов подкрылка со штатной и двумя сменными облицовками, зазор до колеса на полном вывороте и поведение при отрыве.

## Посадка оптики и отрыв панелей

[Автономные тесты и ограничения](Docs/Handoff/Release.md). Требуются повторное запекание и просмотр 2114 с игровыми материалами, проверка сменных бамперов и крышек в UE. У 15 моделей остались пересечения с кузовом на шагах после первого шага отрыва. Проверки Win64 и RX 6600 остаются открытыми.

## Контакты между деталями и общий шаг

[Сравнение, проверки и следующий шаг](Docs/Handoff/PanelPairs.md). Автономные тесты пройдены. UE 5.6 и Win64 требуют проверки с повторным импортом.

| Где | Риск и проверка |
|---|---|
| `PosadkaPanelContact.h:63–163`, `PosadkaPanels.h:668–783, 858–919` | Проверить соприкосновение на смятом передке, повторный наезд, опору на бампер при отъезде и ошибку выпуклой оболочки у арок. В первые 0,25 с в автономном тесте остаются пересечения. Проверить пик при одновременном отрыве нескольких деталей на разных машинах. |
| `PosadkaCar.cpp:300–316, 358–369`, `PosadkaDamage.cpp:252–260`, `PosadkaPanelClock.h:11–56` | Проверить неподвижную машину на улице, перенос в гараж, F6 в замедлении, повторный удар и ремонт. Для припаркованной машины в коде по-прежнему используется плоская опора, в том числе при выходе пешком. |
| `PosadkaCivilCar.cpp:378–413`, `PosadkaCivilDamage.cpp:64–71, 109–161, 260, 343` | После перевода каркаса и панелей на единый шаг 120 Гц лучи дороги используют смещения ступиц прошлого кадра, а высоты подвески пересчитываются по новым смещениям в том же кадре. Проверить при сильном ударе на бордюре, на склонах и на границе углов курса. В smoke убедиться, что повторный удар отделяет обе фары, капот и бампер. |

## Свободные детали после отрыва

[Протокол и сценарий Windows](Docs/Handoff/Debris.md). Статус кода `364f928` — автономная проверка C++ пройдена. Сборка UE, повторный импорт и cook требуются.

| Где | Что проверить в UE 5.6 |
|---|---|
| `PosadkaPanelData.h:7–14`, `PosadkaBake.Build.cs:11–14`, `PosadkaBakeCommandlet.cpp:139–166` | UHT должен собрать класс [UAssetUserData](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UAssetUserData?application_version=5.6) игрового модуля. Проверить линковку редактора, сохранение и повторное чтение массива миллиметров через [UStaticMesh](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UStaticMesh?application_version=5.6). |
| `PosadkaMode.cpp:1768–1782`, `PosadkaDebrisWorld.h:33–48` | В smoke контролируется наличие выборок установленных деталей в момент выбора 24 машин. Отдельно проверить сменные меши и замену уже оторванной панели перед ремонтом. |
| `PosadkaCar.cpp:249–294, 303–312, 350–398`, `PosadkaCivilDamage.cpp:141–147` | Проверить переход от локальной к мировой позе при отрыве с уклоном, на крыше и в движущемся потоке. На стенде сохраняется подложка без трассировок. |
| `PosadkaDebrisWorld.h:49–64`, `PosadkaDebris.h:33–84` | Проверить реальные ответы [UWorld](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorld?application_version=5.6) для статических треугольников, бордюров, тонких оград, столбов и стволов. Сравнить стоимость запросов `PosadkaDebris` в Unreal Insights. |
| `PosadkaPanels.h:201–230, 433–536, 696–768` | Проверить устойчивость контактов у края настила и вклад мелких складок материала. Контакты между обломками разных машин и с чужими кузовами пока отсутствуют. Деталь, упавшая на 40 м ниже места отрыва за пределами загруженной карты, перестаёт обновляться. |

## Этап 0. Съёмка

**Сборка Win64 и съёмка на DX12 пока не подтверждены.** Сверены прямые вызовы движка в `PosadkaShots.cpp`, изменения режима игры, HUD и дождя, аргументы [запуска серии](Shots.md) и подготовки с `-Smoke`, а также текущие настройки рендера. Аудит не охватывает целиком унаследованные модули, импортёры и отдельный интерактивный запуск `-Play`.

Пути указаны от `unreal/`. Файлы C++ без префикса лежат в [Source/Posadka35](Source/Posadka35/). Наличие API в справочнике Epic 5.6 позволяет проверить назначение и типы. Полноту подключений, значения аргументов по умолчанию и экспорт символов покажет сборка.

### Подтверждено по документации и коду

| Участок | Что сверено |
|---|---|
| `Prepare.ps1` 459, 465, 510, 529, 595 | [Win64 Development Editor][build], [командлет Python][py] с `-run=pythonscript -script=…`. Для `-run=PosadkaBake` определён [UCommandlet][UCommandlet] с [Main](Source/PosadkaBake/Private/PosadkaBakeCommandlet.cpp#L533). Ключ `-nosound` для пробного запуска упомянут в [FApp][FApp]. |
| `Shots.ps1` 48–50 и `Prepare.ps1` 465, 595 | [Запуск проекта с -game][start]. В [справочнике аргументов][cmd] есть `-dx12`, `-windowed`, `-ForceRes`, `-ResX`, `-ResY`, `-NoVSync`, `-unattended`, `-NoSplash`, `-abslog`, `-stdout`. |
| `PosadkaMode.cpp` 144, 230–235, 1354, 1469–1481 и `PosadkaShots.cpp` 38 | `-PosadkaShots`, `-P35Run=` и `-PosadkaSmoke` обрабатывает проект через [FCommandLine::Get][FCommandLine] и [FParse::Param/Value][FParse]. Выбор режима идёт в [BeginPlay, затем Tick][AActor]. |
| `PosadkaMode.h` 108–114 и `PosadkaShots.cpp` 38–62, 124–139 | [Transient][props], [TSharedPtr][TSharedPtr] и [MakeShared][MakeShared]. [FPaths][FPaths] даёт путь Saved, преобразование в абсолютный путь и проверку каталога и файла. [FString::Printf][fs], [UTF8_TO_TCHAR][utf], [SaveStringToFile][FFileHelper], [UE_LOG][log], [RequestExit][FGenericPlatformMisc]. |
| `PosadkaShots.cpp` 52–62, 85, 95, 117–123 | [SpawnActor][UWorld], [GetCameraComponent][ACameraActor], [bConstrainAspectRatio, SetAspectRatioAxisConstraint, SetFieldOfView][UCameraComponent], [AspectRatio_MaintainXFOV][EAspectRatioAxisConstraint]. [AActor][AActor] даёт преобразование, перемещение и отключение тика. [TransformPosition][TTransform] переводит координаты из локальных в мировые. [SetVisibility][USceneComponent] принимает флаг распространения на дочерние компоненты. |
| `PosadkaShots.cpp` 103–115 | [GetComponentLocation][USceneComponent], [FCollisionQueryParams][FCollisionQueryParams], [FCollisionObjectQueryParams][FCollisionObjectQueryParams] с [ECC_WorldStatic][ECollisionChannel], [LineTraceSingleByObjectType][UWorld], [ImpactNormal и ImpactPoint][FHitResult]. |
| `PosadkaShots.cpp` 122–123, 185–199 и `PosadkaShower.cpp` 265–266 | [APlayerController][APlayerController] содержит `SetViewTarget`, `GetViewTarget`, `bShowMouseCursor`, `GetViewportSize`, `GetPlayerViewPoint` и [TObjectPtr][ptr] для [APlayerCameraManager::GetFOVAngle][APlayerCameraManager]. Код дождя принимает поле по ссылке. Для проверки направления и угла служат [Rotation и Equals][TVector], [Vector][TRotator] и [Abs][FGenericPlatformMath]. |
| `PosadkaShots.cpp` 157–179, 189, 209 | [Seconds и ToMilliseconds(uint32)][FGenericPlatformTime], [GGameThreadTime, GRenderThreadTime, GRHIThreadTime][RenderCore] в циклах без простоя, [RHIGetGPUFrameCycles(uint32 GPUIndex)][RHI]. [FScreenshotRequest][FScreenshotRequest] поддерживает проверку ожидания и запрос с именем файла, флагами UI, суффикса и HDR. |
| `PosadkaHud.cpp` 82, 291, 305 и `PosadkaMode.cpp` 2368–2372 | Выход из [DrawHUD][AHUD], [RoundToInt32][FGenericPlatformMath] для `%d`. После переименования в `HoodMesh` используются [FindRef][TMapBase], [GetNumMaterials и GetMaterial][UMeshComponent], [базовый материал][UMaterialInterface] и [GetFName][UObjectBase]. |

### Отдельный клиент для Windows

Сверены [BuildCookRun и независимые этапы упаковки и запуска](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine?application_version=5.6), [импорт Python без окна][py], [Io Store и установка зависимостей](https://dev.epicgames.com/documentation/en-us/unreal-engine/project-section-of-the-unreal-engine-project-settings?application_version=5.6). В [справочнике аргументов][cmd] есть `-dx12`, `-fullscreen`, `-ResX`, `-ResY`, `-ExecCmds`. Сверены [синтаксис нескольких команд](https://dev.epicgames.com/documentation/en-us/unreal-engine/console-variables-cplusplus-in-unreal-engine?application_version=5.6), [четыре переменные sg.*][vars] и [режим High для Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine?application_version=5.6). Рекомендация по частоте кадров в документации относится к консолям.

### Настройки проекта

[Config/DefaultEngine.ini](Config/DefaultEngine.ini) 2–8 задаёт [карту и режим][UGameMapsSettings] и [Windows RHI][win]. В [справочнике консольных переменных UE 5.6][vars] найдены **все 11** имён из строк 11–21. Ниже приведены значения проекта.

| Строки | Настройки | Ожидаемый эффект |
|---|---|---|
| 11–13 | `r.DefaultFeature.AutoExposure=True`, `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True`, `r.DefaultFeature.MotionBlur=False` | Автоэкспозиция с расширенным диапазоном, размытие движения отключено по умолчанию |
| 14–16 | `r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1`, `r.Lumen.TranslucencyReflections.FrontLayer.EnableForProject=True` | Lumen для освещения и отражений, включая передний слой прозрачных поверхностей |
| 17–19 | `r.GenerateMeshDistanceFields=True`, `r.Shadow.Virtual.Enable=1`, `r.AntiAliasingMethod=4` | Поля расстояний, виртуальные карты теней, TSR |
| 20–21 | `r.Nanite.ProjectEnabled=True`, `r.AllowStaticLighting=False` | Поддержка Nanite на совместимом оборудовании, статическое освещение отключено |

### Что ещё проверить в установленной UE 5.6

| Файл и строки | Неопределённость и риск | Как проверить |
|---|---|---|
| `BuildWindows.ps1` 17–40, 49–76 | Не проверены все ключи UAT в 5.6, работа импорта без GPU и фактические имена установщика и контейнеров. Обе игровые проверки при `-PackageOnly` пропущены. | Сверить с `RunUAT.bat BuildCookRun -Help`, собрать Win64, извлечь ZIP и запустить на чистой Windows без установленного UE. |
| `Play-RX6600.cmd` 9 | Внешний запуск, драйвер и пользовательские настройки могут изменить разрешение, масштаб и качество. | Проверить фактическое разрешение, значения sg.* и r.ScreenPercentage при старте, после F8 и перехода в гараж. Измерить время CPU/GPU на ноутбуке. |
| `Prepare.ps1` 459 | Для связки `Build.bat -Project=… -WaitMutex -NoHotReloadFromIDE` не подтверждены все ключи UBT. Возможна ошибка запуска сборки. | Сверить с разбором аргументов в `Engine/Source/Programs/UnrealBuildTool` установленной версии. Проверить код выхода 0 и сборку `Posadka35Editor`. |
| `Prepare.ps1` 465 | В [таблице Epic][cmd] отсутствует `-nop4`, а `fullstdoutlogoutputs` отличается от переданного `-FullStdOutLogOutput`. Возможны обращение к Perforce и неполный stdout. | Проверить обработчики ключей в исходниках 5.6. В журналах импорта проверить статус source control и маркеры успешного завершения, отдельно сравнить stdout. |
| `Prepare.ps1` 510, 529, 595 | Загрузка плагина Python, регистрация командлета и пробный запуск зависят от установленного редактора. При сбое серия не начнётся. | Проверить в `Saved/Logs/Posadka-*.log` маркеры `POSADKA_MATERIALS_OK`, `POSADKA_MESHES_OK` и `POSADKA_SMOKE_OK`. |
| `PosadkaShots.cpp` 38, 52, 59, 103, 108–110, 117, 120, 122, 131–132, 139 | Справка не показывает все значения аргументов по умолчанию и развёртку `SCENE_QUERY_STAT`. Возможна ошибка компиляции без общего набора заголовков. | Собрать без Unity Build. При ошибке сверить объявления в `Parse.h`, `World.h`, `CollisionQueryParams.h`, `Actor.h`, `PlayerController.h`, `FileHelper.h`, `PlatformMisc.h` и видимость типов из `Engine/HitResult.h` и `Engine/EngineTypes.h`. |
| `Config/DefaultEngine.ini` 2–4, 7–8, 11–21 и `Shots.ps1` 48–49 (`-game`, `-dx12`) | Карта способна переопределить режим, профиль устройства и драйвер могут изменить фактический рендер. | Сверить карту Entry, PosadkaMode, выбранный адаптер, D3D12 и SM6 по журналу. В отдельном запуске запросить значения перечисленных переменных в консоли. |
| `PosadkaShots.cpp` 85–89, 103–119, 171, 185–209 | Трассировка может не найти опору. Проверки камеры и видимости не исключают перекрытия объекта, чёрного кадра и отсутствия видимых капель. | Сверить фактический размер и позы в `cameras.csv`, открыть все 12 PNG. Особенно проверить одинаковый ракурс 03 и 04, дождь на 04 и лицо водителя на 10. |
| `PosadkaShots.cpp` 157, 176–179 и `Posadka35.Build.cs` 9–10 | Справка не гарантирует линковку с DLL и доступность счётчиков на данном DX12. GPU может вернуть предыдущий замер или ноль. | Проверить линковку RenderCore и RHI, 1440 строк `samples.csv` и число валидных CPU/GPU-замеров в `timings.csv`. Сопоставить с `stat unit` в отдельном запуске. |
| `PosadkaShots.cpp` 131–139, 160–165, 209 и `Shots.ps1` 53–61 | Окончание запроса не доказывает успешную запись файла. Возможны тайм-аут и неполная серия. | Проверить `POSADKA_SHOTS_OK count=12`, успешный выход процесса, результат `ShotReport.ps1` и открытие файлов из архива. |
| `Source/PosadkaBake/Private/PosadkaBakeCommandlet.cpp` 451–459, `PosadkaMode.cpp` 1287, `Prepare.ps1` 579–581 | Для штатного фартука ВАЗ-2104 запекается новая форма пяти сплиттеров. Риск при сборке Win64 — отсутствие дополнительных сеток с суффиксом `_low` или неверная посадка после смены бампера. Используются существующие `SaveMesh`, `Attach` и [UTF8_TO_TCHAR][utf]. | Выполнить повторный импорт. Проверить в гараже штатный и низкий бамперы с той же губой, режим без сплиттера и поведение детали при смятии. Сверить передок в кадре 07. |

[cmd]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-commandline-arguments-reference?application_version=5.6
[start]: https://dev.epicgames.com/documentation/en-us/unreal-engine/running-unreal-engine?application_version=5.6
[py]: https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python?application_version=5.6
[props]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-uproperties?application_version=5.6
[ptr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/object-pointers-in-unreal-engine?application_version=5.6
[fs]: https://dev.epicgames.com/documentation/en-us/unreal-engine/fstring-in-unreal-engine?application_version=5.6
[utf]: https://dev.epicgames.com/documentation/en-us/unreal-engine/character-encoding-in-unreal-engine?application_version=5.6
[log]: https://dev.epicgames.com/documentation/en-us/unreal-engine/logging-in-unreal-engine?application_version=5.6
[vars]: https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference?application_version=5.6
[win]: https://dev.epicgames.com/documentation/en-us/unreal-engine/windows-settings-in-the-unreal-engine-project-settings?application_version=5.6
[build]: https://dev.epicgames.com/documentation/en-us/unreal-engine/building-unreal-engine-from-source?application_version=5.6
[FGenericPlatformTime]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformTime?application_version=5.6
[FGenericPlatformMisc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformMisc?application_version=5.6
[FGenericPlatformMath]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FGenericPlatformMath?application_version=5.6
[FCommandLine]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FCommandLine?application_version=5.6
[FParse]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FParse?application_version=5.6
[FPaths]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FPaths?application_version=5.6
[FFileHelper]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FFileHelper?application_version=5.6
[TVector]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TVector?application_version=5.6
[TRotator]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TRotator?application_version=5.6
[TTransform]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TTransform?application_version=5.6
[TMapBase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TMapBase?application_version=5.6
[TSharedPtr]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TSharedPtr?application_version=5.6
[MakeShared]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/MakeShared?application_version=5.6
[FApp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/FApp?application_version=5.6
[UWorld]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorld?application_version=5.6
[AActor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/AActor?application_version=5.6
[UCameraComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UCameraComponent?application_version=5.6
[ACameraActor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ACameraActor?application_version=5.6
[EAspectRatioAxisConstraint]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/EAspectRatioAxisConstraint?application_version=5.6
[APlayerController]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/APlayerController?application_version=5.6
[APlayerCameraManager]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/APlayerCameraManager?application_version=5.6
[USceneComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USceneComponent?application_version=5.6
[FCollisionQueryParams]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FCollisionQueryParams?application_version=5.6
[FCollisionObjectQueryParams]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FCollisionObjectQueryParams?application_version=5.6
[FHitResult]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FHitResult?application_version=5.6
[ECollisionChannel]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ECollisionChannel?application_version=5.6
[FScreenshotRequest]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FScreenshotRequest?application_version=5.6
[AHUD]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/AHUD?application_version=5.6
[UMeshComponent]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMeshComponent?application_version=5.6
[UMaterialInterface]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialInterface?application_version=5.6
[UCommandlet]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UCommandlet?application_version=5.6
[UObjectBase]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObjectBase?application_version=5.6
[UGameMapsSettings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/EngineSettings/UGameMapsSettings?application_version=5.6
[RenderCore]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RenderCore?application_version=5.6
[RHI]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/RHI?application_version=5.6

## Этап 1. Положение солнца и существующий свет

Расчёт [положения солнца](Docs/Sun.md) использует стандартный C++ без новых вызовов движка или CVar. Ниже приведена проверка существующего освещения в `PosadkaMode.cpp` на строках 360–501 ревизии `54a96ca`. Ссылки ведут на документацию Epic 5.6. Сборка Win64, фактические значения CVar и картинка на DX12 пока не проверены.

| Файл и строки | Что подтверждает Epic | Риск и проверка |
|---|---|---|
| `PosadkaMode.cpp:360–384,454–466` | [UPostProcessComponent][pp] содержит `bUnbound` и `Settings`. В [FPostProcessSettings][settings] есть все 14 используемых полей и их `bOverride_…`, включая `ColorSaturation` и `ColorContrast` типа `FVector4`. `AutoExposureMethod` принимает [AEM_Histogram][hist]. | При расширенном диапазоне Min/Max Brightness задаются в [EV100][ev]. Проверить гистограмму, сохранность светлых деталей и выход из гаража после адаптации. Для [отражений Lumen][lumen] на первом прозрачном слое нужна также настройка проекта. |
| `PosadkaMode.cpp:385–393,469–470,474–477` | Солнце и луна — [UDirectionalLightComponent][sun]. `SetAtmosphereSunLight(bool)`, `SetAtmosphereSunLightIndex(int32)`, **`SetLightSourceAngle(float)`**. Углы 0,54° и 0,52° задают полный угловой диаметр. `SetLightColor` и `SetIntensity` унаследованы от [ULightComponent][light]. | Только луне задан индекс 1. Проверить [индексы 0 и 1][atmos], направление света и тени в сумерках. В `SetLightColor` здесь и на строке 433 опущен аргумент `bSRGB`. Сверить значение по умолчанию в `LightComponent.h` и фактический цвет. |
| `PosadkaMode.cpp:394,494` | [USkyAtmosphereComponent][mie] принимает `SetMieScatteringScale(float)` — множитель рассеяния Ми. | Сравнить дальний план при сухой и мокрой погоде. Дымка складывается с высотным туманом. |
| `PosadkaMode.cpp:396–404,495–499` | [AVolumetricCloud][actor] создаётся через [SpawnActor][world]. [FindComponentByClass][find] ищет [UVolumetricCloudComponent][cloud]. У него есть `SetViewSampleCountScale`, `SetVisibleInRealTimeSkyCaptures`, `SetTracingMaxDistance`, `SetLayerBottomAltitude`, `SetLayerHeight`. Последние три величины задаются в км. | Отсутствие компонента пропускается без ошибки. Проверить появление облаков, назначенный материал и шум на горизонте при масштабе выборок 0,85. |
| `PosadkaMode.cpp:407–412,479–483` | [UExponentialHeightFogComponent][fog] поддерживает `SetFogHeightFalloff`, `SetStartDistance`, `SetVolumetricFog`, `SetVolumetricFogDistance`, `SetVolumetricFogScatteringDistribution`, `SetFogDensity`, `SetFogInscatteringColor`. | Старт 450 см относится к высотному туману. У объёмного тумана свой `VolumetricFogStartDistance`, дальность здесь 104 м. По справке компонента при `r.SupportExpFogMatchesVolumetricFog=1` вместо цвета используется Emissive. В общем справочнике 5.6 это имя не подтверждено. В проекте его не задаём. Проверить цвет при смене времени суток. |
| `PosadkaMode.cpp:423–424,471,478` | [USkyLightComponent][sky] имеет собственные `SetRealTimeCapture(bool)` и `SetIntensity(float)`. | Проверить отражения после смены погоды. При разделении захвата по кадрам обновление занимает несколько кадров. |
| `PosadkaMode.cpp:427–439,447,472` | [USpotLightComponent][spot] задаёт `SetInnerConeAngle` и `SetOuterConeAngle`, [UPointLightComponent][point] — `SetSourceRadius`, [ULocalLightComponent][local] — `SetAttenuationRadius` и `SetIntensityUnits` в [люменах][units], [ULightComponentBase][base] — `SetCastShadows`. Управление фарами читает [TOptional::Get][optional]. | Проверить две фары ночью и отключение в гараже. Радиус источника 7 см, дальность 65 м. |
| `PosadkaMode.cpp:384–385, 388, 391, 394, 401, 407, 423, 427–430, 439, 447, 469–471, 474, 481` | [USceneComponent][scene] задаёт `SetMobility`, `SetupAttachment`, `SetRelativeLocationAndRotation`, `SetWorldRotation`, `SetVisibility`. Создание компонентов через [NewObject][new], регистрация через [RegisterComponent][reg]. | Справка опускает часть значений аргументов по умолчанию. Проверить сокращённые вызовы сборкой редактора, затем дважды войти в гараж и выйти. |
| `PosadkaMode.cpp:473,484–494` | `SetScalarParameterValue(FName,float)` возвращает `void` у [UMaterialInstanceDynamic][mid] и `bool` у [UMaterialParameterCollectionInstance][mpc], полученного через [UWorld][world]. | `Emission` и `RoadWetness` — имена проекта. Проверить свечение фонарей и материал мокрой дороги. Ошибка поиска `RoadWetness` прервёт обновление атмосферы. |

[pp]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UPostProcessComponent?application_version=5.6
[settings]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FPostProcessSettings?application_version=5.6
[hist]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/EAutoExposureMethod?application_version=5.6
[ev]: https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine?application_version=5.6
[lumen]: https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine?application_version=5.6
[sun]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UDirectionalLightComponent?application_version=5.6
[light]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ULightComponent?application_version=5.6
[atmos]: https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine?application_version=5.6
[mie]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USkyAtmosphereComponent?application_version=5.6
[actor]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/AVolumetricCloud?application_version=5.6
[world]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorld?application_version=5.6
[find]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/AActor?application_version=5.6
[cloud]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UVolumetricCloudComponent?application_version=5.6
[fog]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UExponentialHeightFogComponent?application_version=5.6
[sky]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USkyLightComponent?application_version=5.6
[spot]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USpotLightComponent?application_version=5.6
[point]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UPointLightComponent?application_version=5.6
[local]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ULocalLightComponent?application_version=5.6
[units]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ELightUnits?application_version=5.6
[base]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ULightComponentBase?application_version=5.6
[optional]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/TOptional?application_version=5.6
[scene]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/USceneComponent?application_version=5.6
[new]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/NewObject?application_version=5.6
[reg]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UActorComponent?application_version=5.6
[mid]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialInstanceDynamic?application_version=5.6
[mpc]: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UMaterialParameterCollectionInst-?application_version=5.6

## Интеграция автомобилей и подготовка Win64

Статус и прогоны C++ приведены в [журнале приёмки](Docs/Handoff/Integration.md). Пункты ниже ожидают проверки на Windows с UE 5.6.

| Участок | Риск и способ проверки |
|---|---|
| `Source/PosadkaBake/Private/P35Lineup.h:228–243`, `PosadkaBakeCommandlet.cpp:304–320,460–525` | Проверить финальные статические меши после импорта. Трансформация касательных в UE может отличаться от экспорта. Осмотреть блики, габариты, раздельный и цельный кузов, обвесы Tico, открытие капота и переход к повреждённой модели |
| `Source/Posadka35/PosadkaPanels.h:609–646,730–810` | Сетка WPO и переход к зафиксированному полю могут давать локальные пересечения, особенно на стыке крыла, бампера и обратной стороны капота. Проверить 2104 при 72 км/ч, поведение четырёх классических фартуков и крайние углы обзора |
| `Source/Posadka35/PosadkaDamage.cpp:109–124,152–203`, `PosadkaCivilDamage.cpp:86,155–181` | Нужна проверка привязки MID, half-формата и времени загрузки текстур при нескольких столкновениях. Проверить, что фары не получают второе смещение, пучок движется вместе с корпусом, после ремонта не остаются материалы оторванных деталей |
| `BuildWindows.ps1:42–106` | Реальные UAT и запуск упакованного клиента пока не выполнялись. Проверить `-ZipAfterSmoke`, содержимое ZIP, `package.json` и запуск с RX 6600 без редактора. Учесть свободное место после распаковки и прогрева кэша |

## Повторные удары и видимые панели

[Протокол, замеры C++ и кадры Blender](Docs/Handoff/PanelContact.md). В установленной UE 5.6 нужно выполнить следующие проверки.

| Участок | Что проверить на Win64 |
|---|---|
| `Source/Posadka35/PosadkaPanels.h:325–389,457–466,625–655` | При повторном ударе и отрыве последней петли поза меняется непрерывно. Проверить наследование скорости у двери, движение обломков в мире, пики памяти и CPU при одновременном захвате полей. В гараже и потоке размер шага может зависеть от частоты кадров |
| `PosadkaPanels.h:771–850`, `Source/PosadkaBake/Private/P35Niva.h:694–696`, `P35MatizFront.inl:42–66,335–356` | После повторного импорта проверить усилители капота, световые блики и кромки. `Tests/DamageSampling.h` имитирует часть `Content/Python/make_materials.py:834–873,903–909` на CPU. Аппаратная фильтрация, тангенты и реальное смещение вершин требуют наблюдения в игре |
| `PosadkaPanels.h:906–965`, `PosadkaDamage.cpp:181–184,229–232`, `PosadkaCivilDamage.cpp:141–150` | Проверить опору номера 2104, нижний щиток 2114 при косом ударе, отрыв и смену обвесов. Измерить дополнительную передачу данных на GPU после остановки каркаса |
| `PosadkaLenses.cpp:143–158`, `PosadkaDamage.cpp:285–349`, `PosadkaShower.cpp:254` | Проверить AttachToComponent при замене детали и повторной установке машины, `-PosadkaSmoke` и ночное вождение. Фара должна освещать дорогу по оси повреждённого корпуса, после обрыва гаснуть и перестать подсвечивать дождь. Возможна задержка изменения яркости на тик |
