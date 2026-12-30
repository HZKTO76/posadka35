# Источники материалов для передачи проекта

Запись относится к файлам [Docs/Handoff](Docs/Handoff) в ветке `codex/ue56-handoff`. Это контрольные изображения и данные для разработки. В Content их добавлять не требуется. Сведения о ранее существовавших ресурсах проекта приведены в [README](README.md#источники).

| Файлы | Источник и использование |
|---|---|
| [На спор](Docs/Handoff/BellTake.md) | Игровые сетки и позы проекта, рендеры Blender Cycles. Звук гаража и реквизита из C++. YA TSAREV — предоставленный для проекта трек `audio/r/r02.mp3`, тот же объект Git в `Content/PosadkaStory/Music`. Музыка не распространяется по свободной лицензии. [CC0](ThirdParty/minimp3/LICENSE) относится только к декодеру minimp3. |
| `Oblique-72.mp4`, `impact.csv` | Собственная запись расчёта кузова проекта. Видеоряд отрендерен в Blender Cycles без аудиодорожки. Исходный расчёт см. в [BodyField.cpp](Tests/BodyField.cpp). |
| `case-*.png`, `apron-before*.png`, `Tico-*.png` | Собственные рендеры автомобилей и гаража проекта в Blender Cycles. Изображения используют геометрию и материалы из проекта. |
| `reference-21041.jpg`, фото в `Crash.jpg` и `Compare.html` | [2006 VAZ 21041 (ХWК) blue front.jpg](https://commons.wikimedia.org/wiki/File:2006_VAZ_21041_%28%D0%A5W%D0%9A%29_blue_front.jpg), Throwawayacc222, 2 ноября 2025, Wikimedia Commons, [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). В составе сравнения использована фотография целого автомобиля. |
| `Crash.jpg`, `Compare.html` | Собственная вёрстка, рендеры проекта и указанная выше фотография. |
| [Фотография Tico SX](https://commons.wikimedia.org/wiki/File:Daewoo_Tico_SX_in_Krak%C3%B3w_-_rear.jpg) | Lukas 3z, Wikimedia Commons, CC BY-SA 4.0. Только ссылка для сверки формы. Фотография в ветку не включена. |

Сторонние файлы с Fab, Megascans, MetaHuman, CGTrader, Sketchfab и 3D CAD Browser в этот набор не добавлялись. Для новых материалов в публичном репозитории допустимы собственные работы и CC0. Для отдельных локальных ресурсов указывайте точное имя, ссылку, условия использования и путь импорта.
