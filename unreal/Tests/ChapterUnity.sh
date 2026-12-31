#!/usr/bin/env bash
# Из unreal/ — bash Tests/ChapterUnity.sh
# Проверка порядка заголовков игровых сцен и микшера в одной единице
# трансляции C++20. Не требует UE, не подменяет сборку проекта через UBT.
set -euo pipefail
src=Source/Posadka35
# Сохраняем порядок реальных подключений. Исключаем только объекты движка
# и PosadkaMode.h с UHT. Новые заголовки сцен попадут в обе проверки.
audio=$(sed -n '/^#include "PosadkaMode\.h"/d; /^#include "Posadka[^"]*\.h"/p' "$src/PosadkaChapterSound.cpp")
test -n "$audio"
check() {
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic -fsyntax-only \
        -I"$src" "$@" -x c++ -
}
# В №68–70 функции Place для реквизита могли затенить размещение звука.
printf '%s\n' "$audio" | check -include PosadkaStarletStage.h
printf '%s\n' "$audio" '#include "PosadkaStarletStage.h"' | check
echo "ChapterUnity: PosadkaStarletStage.h before and after chapter audio OK"
