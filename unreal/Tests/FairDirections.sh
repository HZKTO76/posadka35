#!/usr/bin/env bash
# Общая камера, проверка стоянки, координаты карты и заглушки Canvas с №28.
set -euo pipefail
bash Tests/DawnDirections.sh "${1:?Usage: bash Tests/FairDirections.sh output-directory}" Fair
