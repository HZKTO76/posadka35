#!/bin/bash
# go.sh 'js' … : логика игры без браузера. /home/claude/game/site/ в сценариях подменяется на папку проекта
cd "$(dirname "$0")"; ROOT="$(cd ../.. && pwd)"; A=(); for a in "$@"; do a="${a//\/home\/claude\/game\/site\//$ROOT/}"; a="${a//\/home\/claude\/game\/nt\//$ROOT/tools/test/}"; A+=("$a"); done
exec timeout ${TMO:-580} node --max-old-space-size=${MEM:-1800} --import ./reg.mjs run.mjs "${A[@]}" 2>&1 | cut -c1-400
